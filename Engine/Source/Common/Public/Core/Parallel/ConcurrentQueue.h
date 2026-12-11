
/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 */

#pragma once

#include "ParallelDefinition.h"
#include "Platform/GenericPlatformAtomicPointer.h"
#include "Core/Mallocator/PMR.h"

#include "Core/Assert.h"
#include "Template/ReferenceTemplate.tpp"

/**
 * Enumerates concurrent queue modes.
 */
enum class EConcurrentQueueMode : TUINT8
{
	Spsc, // Single Producer Single Consumer
	Mpsc, // Multiple Producer Single Consumer
	Mpmc, // Multiple Producer Multiple Consumer
};

/**
 * Actually use atomic pointer is significantly faster (2x) than using raw ptr in TestParallel.cpp benchmark,
 * Try turn this on/off and compare TestParallel.cpp benchmark
 */
#define QUEUE_NEXT_NODE_USE_ATOMIC_PTR 1

/**
 * Structure for the internal linked list.
 */
template <typename T>
struct MS_ALIGN(HLVM_MALLOC_ALIGNMENT) TConcurrentQueueNode
{
	TConcurrentQueueNode() = default;
	explicit TConcurrentQueueNode(T&& InItem) noexcept
		: mItem(FwdTemp<T>(InItem))
	{
	}
#if QUEUE_NEXT_NODE_USE_ATOMIC_PTR
	TAtomicPointer<TConcurrentQueueNode*> mNextNode;
#else
	TConcurrentQueueNode* mNextNode{ nullptr };
#endif
	T mItem;
} GCC_ALIGN(HLVM_MALLOC_ALIGNMENT);

/**
 * Lock-free concurrent queue, inspired by Unreal Engine's TQueue
 */
template <typename T,
	EConcurrentQueueMode Mode = EConcurrentQueueMode::Mpmc,
	bool				 bCountSize = false,
	// Default to std::allocator to use new/delete
	CPMRMallocator<TConcurrentQueueNode<T>> AllocatorType = TPMRStd<TConcurrentQueueNode<T>>>
class TConcurrentQueue
{
#define QUEUE_IS_MP (Mode == EConcurrentQueueMode::Mpsc || Mode == EConcurrentQueueMode::Mpmc)
#define QUEUE_IS_SC (Mode == EConcurrentQueueMode::Mpsc || Mode == EConcurrentQueueMode::Spsc)
#define QUEUE_IS_MC (Mode == EConcurrentQueueMode::Mpmc)
	/*
	 *  Concurrent Queue : Emulation
	 *  mHead = mTail
	 *
	 *  Push 1
		OldHead1=null NewNode1=SomePtr
		Push 2
		OldHead2=null NewNode2=SomePtr

		Push 2 Interlock step1
		OldHead2 = mHead = mTail
		mHead = NewNode2

		Push 1 Interlock step1
		OldHead1 = mHead = NewNode2
		mHead = NewNode1

		Push 2 Interlock step2
		OldHead2->Next = mTail->Next = NewNode2

		Pop
		mTail->Next is poped
		delete mTail
		mTail = mTail->Next
		mTail->Item = Empty

		Push 1 Interlock step2
		OldHead1->Next = NewNode2->Next = mTail->Next = NewNode1
	 */

public:
	using ValueType = T;
	using QueueNodeType = TConcurrentQueueNode<T>;

	NOCOPYMOVE(TConcurrentQueue);
	TConcurrentQueue()
	{
		mHead = mTail = std::construct_at(R_C(QueueNodeType*, Mallocator.allocate()));
		HLVM_ASSERT_F(mHead.IsLockFree(), TXT("TAtomicPointer is not lock free"));
	}

	~TConcurrentQueue() noexcept
	{
		while (QueueNodeType* temp = mTail)
		{
			mTail = mTail->mNextNode;
			HLVM_ATOMIC_THREAD_FENCE();
			std::destroy_at(temp);
			Mallocator.deallocate(temp);
		}
	}

	/**
	 * ConcurrentQueue Push always success, so there is no different between TryPush or not,
	 * It is just compilance with other Queue interface
	 */
	template <bool bTryPush = false>
	bool Push(const T& item) noexcept
		requires(std::is_copy_constructible_v<T>)
	{
		if (bStopFlagByUser)
			HLVM_UNLIKELY
			{
				return false;
			}
		else
			HLVM_LIKELY
			{
				QueueNodeType* NewNode = std::construct_at(R_C(QueueNodeType*, Mallocator.allocate()), CopyTemp(item));
				PushInternal(NewNode);
				return true;
			}
	}

	/**
	 * ConcurrentQueue Push always success, so there is no different between TryPush or not
	 * It is just compilance with other Queue interface
	 */
	template <bool bTryPush = false>
	bool Push(T&& item) noexcept
		requires(std::is_move_constructible_v<T>)
	{
		if (bStopFlagByUser)
			HLVM_UNLIKELY
			{
				return false;
			}
		else
			HLVM_LIKELY
			{
				QueueNodeType* NewNode = std::construct_at(R_C(QueueNodeType*, Mallocator.allocate()), MoveTemp(item));
				PushInternal(NewNode);
				return true;
			}
	}

	/**
	 * This is not atomic! Use with caution!
	 * Also make sure that the queue is not empty before calling this function.
	 * Mpmc note: the returned T& escapes the pop lock — another consumer can
	 * still pop/free that node after this call returns. Callers must ensure
	 * single-consumer context or external synchronization.
	 * @return T&
	 */
	T& PeekFront() noexcept
	{
		if constexpr (QUEUE_IS_MC)
		{
			FPopSpinGuard PopGuard(mPopSpin);
			HLVM_ASSERT_F(mTail->mNextNode, TXT("Queue Tail is null"));
			return mTail->mNextNode->mItem;
		}
		else
		{
			HLVM_ASSERT_F(mTail->mNextNode, TXT("Queue Tail is null"));
			return mTail->mNextNode->mItem;
		}
	}

	/**
	 * @tparam bTryPop No blocking and will return false on empty, otherwise return poped result.
	 *
	 * Mpmc mode serializes consumers on mPopMutex: the previous CAS-based pop
	 * let one consumer free (deallocate) nodes another consumer was about to
	 * dereference — use-after-free, reproduced as TestParallel segfaults under
	 * parallel load (docs/P0_R2_BASELINE_2026-09-03.md P0-R2-2). Push stays
	 * lock-free; only the consumer side takes the lock.
	 */
	template <bool bTryPop = true>
	bool PopFront(T& ret) noexcept
	{
		if constexpr (QUEUE_IS_MC)
		{
			for (;;)
			{
				// Advisory pre-check without taking the spin lock: keeps the
				// drain-tail spin RMW-free. The authoritative emptiness check
				// is the locked one below.
				if constexpr (bCountSize)
				{
					if (mCount.load(std::memory_order_relaxed) == 0)
					{
						if constexpr (bTryPop)
						{
							return false;
						}
					}
				}
				QueueNodeType* NodeToFree = nullptr;
				{
					// Critical section kept minimal: swap + move only. The old
					// dummy node becomes unreachable once mTail advances (see
					// the MS-queue argument in the class comment), so its
					// destruction/deallocation happens AFTER the unlock —
					// otherwise allocator work serializes across consumers.
					FPopSpinGuard PopGuard(mPopSpin);
					if (QueueNodeType* PopedNode = mTail->mNextNode)
					{
						NodeToFree = mTail;
						mTail = PopedNode;

						if constexpr (std::is_move_constructible_v<T>)
						{
							ret = MoveTemp(PopedNode->mItem);
						}
						else if constexpr (std::is_copy_constructible_v<T>)
						{
							ret = CopyTemp(PopedNode->mItem);
						}
						else
						{
							HLVM_ASSERT_F(false, TXT("Type {} must be move or copy constructible"), TO_TCHAR_CSTR(typeid(T).name()));
						}
					}
				}
				if (NodeToFree)
				{
					std::destroy_at(NodeToFree);
					Mallocator.deallocate(NodeToFree);

					if constexpr (bCountSize)
					{
						mCount.fetch_sub(1, std::memory_order_relaxed);
					}
					return true;
				}
				// Queue empty at this instant (pop lock released)

				if constexpr (bTryPop)
				{
					return false;
				}
				else
				{
					// Contract: SignalStop is called only after all pushes finished,
					// so empty + stop means nothing more will arrive.
					if (bStopFlagByUser)
					{
						return false;
					}
					std::this_thread::yield();
					{
						// Register as a waiter BEFORE re-checking emptiness, so a
						// producer that linked a node but read waiters==0 just
						// before our increment is caught by the re-check below.
						std::unique_lock<std::mutex> CvLock(mMutex);
						mNumWaiters.fetch_add(1, std::memory_order_acq_rel);
						for (;;)
						{
							bool bEmptyNow;
							{
								FPopSpinGuard PopGuard(mPopSpin);
								bEmptyNow = (mTail->mNextNode == nullptr);
							}
							if (!bEmptyNow || bStopFlagByUser)
							{
								break;
							}
							mCV.wait(CvLock);
						}
						mNumWaiters.fetch_sub(1, std::memory_order_acq_rel);
					}
				}
			}
		}
		else
		{
			while (IsEmpty() && !bStopFlagByUser)
			{
				/**
				 * If only try pop, we should immediate exit with false on empty queue
				 */
				if constexpr (bTryPop)
				{
					return false;
				}
				else
				{
					// Yield and then block until task queue is not empty
					std::this_thread::yield();
					{
						std::unique_lock<std::mutex> lock(mMutex);
						mNumWaiters.fetch_add(1, std::memory_order_acq_rel);
						mCV.wait(lock, [] {
							return true;
						});
						mNumWaiters.fetch_sub(1, std::memory_order_acq_rel);
					}
				}
			}

			if (QueueNodeType* PopedNode = mTail->mNextNode)
			{
				// Step1 swap tail pointer
				QueueNodeType* old_tail = mTail;
				mTail = PopedNode;

				// Step2 assign value
				if constexpr (std::is_move_constructible_v<T>)
				{
					ret = MoveTemp(PopedNode->mItem);
				}
				else if constexpr (std::is_copy_constructible_v<T>)
				{
					ret = CopyTemp(PopedNode->mItem);
				}
				else
				{
					HLVM_ASSERT_F(false, TXT("Type {} must be move or copy constructible"), TO_TCHAR_CSTR(typeid(T).name()));
				}

				// Step3 delete old tail
				std::destroy_at(old_tail);
				Mallocator.deallocate(old_tail);

				if constexpr (bCountSize)
				{
					mCount.fetch_sub(1, std::memory_order_relaxed);
				}
				return true;
			}

			/**
			 * return false on empty queue
			 */
			return false;
		}
	}

	/**
	 * Advisory emptiness check — in Mpmc mode it is serialized on mPopMutex so
	 * the mTail deref cannot race a concurrent pop's deallocation, but the
	 * result can go stale the instant the lock is released. Do not use as a
	 * stopping criterion; use ShouldStopPop().
	 */
	bool IsEmpty() const noexcept
	{
		// bCountSize fast path: a pure atomic load with no node dereference —
		// no UAF window and no RMW traffic, so drain-tail spins stay cheap.
		// Advisory either way (a push links its node before incrementing).
		if constexpr (bCountSize)
		{
			return mCount.load(std::memory_order_relaxed) == 0;
		}
		else if constexpr (QUEUE_IS_MC)
		{
			FPopSpinGuard PopGuard(mPopSpin);
			return mTail->mNextNode == nullptr;
		}
		else
		{
			return mTail->mNextNode == nullptr;
		}
	}

	/**
	 * Advisory check, same Mpmc caveats as IsEmpty().
	 */
	bool NumGreaterThanOne() const noexcept
	{
		if constexpr (QUEUE_IS_MC)
		{
			FPopSpinGuard PopGuard(mPopSpin);
			return mTail->mNextNode != nullptr && mTail->mNextNode->mNextNode != nullptr;
		}
		else
		{
			return mTail->mNextNode != nullptr && mTail->mNextNode->mNextNode != nullptr;
		}
	}

	/**
	 * This method is not for stopping criteria,
	 * User should use while(!Queue.ShouldStopPop()) to check queue should pop or not.
	 * @return size_t Number of elements in the queue
	 */
	size_t Num() const noexcept
		requires(bCountSize)
	{
		return mCount.load(std::memory_order_relaxed);
	}

	/**
	 * Call signal stop after all push finished,
	 * so that poping will not be blocked until queue is popped to empty
	 */
	void SignalStop() noexcept
	{
		bStopFlagByUser = true;
		// Wake blocking poppers so they can observe the stop flag — without
		// this, a consumer asleep in mCV.wait() would never wake to see it.
		{
			std::lock_guard<std::mutex> CvLock(mMutex);
		}
		mCV.notify_all();
	}

	/**
	 * This method is for stopping criteria
	 */
	bool ShouldStopPop() const noexcept
	{
		return bStopFlagByUser && IsEmpty();
	}

private:
	void PushInternal(QueueNodeType* NewNode) noexcept
	{
		QueueNodeType* old_head;
		if constexpr (QUEUE_IS_MP)
		{
			// Step1, swap pointer
			old_head = FGenericPlatformAtomicPointer::AtomicExchange(&mHead, NewNode);
			// Step2, chain pointer
#if QUEUE_NEXT_NODE_USE_ATOMIC_PTR
			FGenericPlatformAtomicPointer::AtomicExchange(&old_head->mNextNode, NewNode);
#else
			HLVM_ATOMIC_THREAD_FENCE();
			old_head->mNextNode = NewNode;
#endif
		}
		else
		{
			// Step1, swap pointer
			old_head = mHead;
			mHead = NewNode;

			// Step2, chain pointer
			// Prevent compiler reordering step2 into step1
			HLVM_ATOMIC_THREAD_FENCE();
			old_head->mNextNode = NewNode;
		}

		if constexpr (bCountSize)
		{
			mCount.fetch_add(1, std::memory_order_relaxed);
		}

		// Notify only when someone can actually be asleep: touching mMutex
		// before notify_one() guarantees the signal lands on a fully-registered
		// waiter (wait() releases mMutex and blocks atomically), but costs a
		// lock per push — the waiter counter keeps try-pop-only workloads
		// (e.g. the thread pool) at zero push-side overhead.
		if (mNumWaiters.load(std::memory_order_acquire) > 0)
		{
			{
				std::lock_guard<std::mutex> CvLock(mMutex);
			}
			mCV.notify_one(); // Notify the poping thread
		}
	}

private:
	/** Holds a pointer to the head (back) of the list. */
	HLVM_CACHE_ALIGN TAtomicPointer<QueueNodeType*> mHead;
	/** Holds a pointer to the tail (front) of the list. */
	TAtomicPointer<QueueNodeType*> mTail;

	/** mMutex for blocking pop. */
	std::mutex				mMutex;
	std::condition_variable mCV;
	/** Number of consumers currently blocked on mCV (gates push-side notify). */
	std::atomic<TINT32> mNumWaiters{ 0 };

	/**
	 * Serializes consumers in Mpmc mode (see PopFront). A spinlock, not a
	 * std::mutex: the critical section is nanoseconds (pointer swap + move +
	 * free), so futex-based locking costs 4x the whole queue benchmark while
	 * an uncontended test_and_set is a single atomic op. Unused in SC modes.
	 */
	mutable std::atomic_flag mPopSpin = ATOMIC_FLAG_INIT;

	/** RAII guard for mPopSpin. */
	struct FPopSpinGuard
	{
		explicit FPopSpinGuard(std::atomic_flag& Flag) noexcept
			: mFlag(Flag)
		{
			while (mFlag.test_and_set(std::memory_order_acquire))
			{
				// Spin-read first to avoid hammering the cacheline with RMWs
				while (mFlag.test(std::memory_order_relaxed))
				{
				}
			}
		}
		~FPopSpinGuard() noexcept
		{
			mFlag.clear(std::memory_order_release);
		}
		NOCOPYMOVE(FPopSpinGuard);
		std::atomic_flag& mFlag;
	};

	/** Whether the queue is quit by user. */
	std::atomic<bool> bStopFlagByUser{ false };

	/** Size of the queue. */
	std::atomic_uint_fast32_t mCount{ 0 };

	AllocatorType Mallocator;

#undef QUEUE_IS_MP
#undef QUEUE_IS_SC
#undef QUEUE_IS_MC
};
#undef QUEUE_NEXT_NODE_USE_ATOMIC_PTR
