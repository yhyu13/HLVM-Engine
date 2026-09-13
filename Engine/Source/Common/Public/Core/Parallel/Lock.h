/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 */

#pragma once

#include "ParallelDefinition.h"
#include "Platform/GenericPlatformAtomicPointer.h"

#ifndef _HLVM_ATOMIC_LOCK_ENABLE_PADDING
	#define _HLVM_ATOMIC_LOCK_ENABLE_PADDING 1
#endif

#if _HLVM_ATOMIC_LOCK_ENABLE_PADDING
	#pragma clang diagnostic push
	#pragma clang diagnostic ignored "-Wunused-private-field"
#endif

// P0-108: the deadlock watchdog is enabled in ALL configs, not just Debug.
// The round-5 hang spun past the 300s harness timeout because Release compiled
// the watchdog out entirely. The expiry path is std::abort (Lock.cpp), which
// is noexcept-safe and lands in the crash-dump machinery. Cost: one timer
// read per lock acquisition, only reachable on the already-contended slow
// path — the fast paths never touch it.
#define _HLVM_DEADLOCK_TIMER 1 // abort on potential dead lock (10s spin)

#define _HLVM_LOCK_NOEXCEPT noexcept(!_HLVM_DEADLOCK_TIMER)

class FAtomicLockGuard
{
public:
	NOCOPYMOVE(FAtomicLockGuard);
	FAtomicLockGuard() = delete;
	explicit FAtomicLockGuard(std::atomic_flag& flag) _HLVM_LOCK_NOEXCEPT;
	~FAtomicLockGuard() noexcept;

private:
	std::atomic_flag* mLock;
};

// @brief Lock/Unlock guard for std::atomic_flag
#define LOCK_GUARD_FLAG(x)                                \
	FAtomicLockGuard TOKENPASTE2LINE(__lock_guard_)((x)); \
	HLVM_ATOMIC_THREAD_FENCE()

/**
 * @brief Type with Lock/Unlock methods
 */
template <typename T>
concept CLockable = requires(T t) {
	{
		t.Lock()
	} -> std::same_as<void>;
	{
		t.Unlock()
	} -> std::same_as<void>;
};

/**
 * @brief Lock/Unlock guard
 * @tparam T  Lockable type
 */
template <CLockable T>
class TAtomicLockGuard
{
public:
	NOCOPYMOVE(TAtomicLockGuard);
	TAtomicLockGuard() = delete;
	explicit TAtomicLockGuard(T& Flag) _HLVM_LOCK_NOEXCEPT : mLock(&Flag)
	{
		mLock->Lock();
	}
	explicit TAtomicLockGuard(std::optional<T>& Flag) _HLVM_LOCK_NOEXCEPT : mLock(Flag.has_value() ? &Flag.value() : nullptr)
	{
		if (mLock)
		{
			mLock->Lock();
		}
	}
	~TAtomicLockGuard() noexcept
	{
		if (mLock)
		{
			mLock->Unlock();
		}
	}

private:
	T* mLock;
};

// @brief Lock/Unlock guard for lockable types (that implement Lock() & Unlock())
#define ATOMIC_LOCK_GUARD(x)                                                                           \
	TAtomicLockGuard<typename TOptionalRemoved<typename TReferenceRemoved<decltype((x))>::Type>::Type> \
		__lock_guard((x));                                                                             \
	HLVM_ATOMIC_THREAD_FENCE()

namespace hlvm_private
{
	HLVM_EXTERN_FUNC void LockAtomic(std::atomic_flag* flag) _HLVM_LOCK_NOEXCEPT;
	HLVM_EXTERN_FUNC void UnlockAtomic(std::atomic_flag* flag) noexcept;
} // namespace hlvm_private

/**
 * @class FAtomicFlagS
 * @brief 一个静态原子标志类
 * @tparam T CRTP pattern in order to inherit static var
 */
template <typename T>
class FAtomicFlagS
{
public:
// @brief Lock/Unlock guard for class that inherit FAtomicFlagS
#define LOCK_GUARD_S()                                          \
	FAtomicLockGuard TOKENPASTE2LINE(__lock_guard_s_)(sc_flag); \
	HLVM_ATOMIC_THREAD_FENCE()

	static void LockS() _HLVM_LOCK_NOEXCEPT
	{
		hlvm_private::LockAtomic(&sc_flag);
	}
	static void UnlockS() noexcept
	{
		hlvm_private::UnlockAtomic(&sc_flag);
	}

	static std::atomic_flag& GetAtomicFlagS() noexcept
	{
		return sc_flag;
	}

protected:
	HLVM_CACHE_ALIGN HLVM_INLINE_VAR HLVM_STATIC_VAR std::atomic_flag sc_flag{ 0 };
};

/**
 * @class FAtomicFlagNI
 * @brief 一个非实例原子标志类
 * @tparam T CRTP pattern in order to inherit static var
 */
template <typename T>
class FAtomicFlagNI
{
public:
	NOINSTANTIATE(FAtomicFlagNI);

	// @brief Lock/Unlock guard for class that inherit FAtomicFlagNI
#define LOCK_GUARD_NI()                                          \
	FAtomicLockGuard TOKENPASTE2LINE(__lock_guard_ni_)(ni_flag); \
	HLVM_ATOMIC_THREAD_FENCE()

	static void LockNI() _HLVM_LOCK_NOEXCEPT
	{
		hlvm_private::LockAtomic(&ni_flag);
	}
	static void UnlockNI() noexcept
	{
		hlvm_private::UnlockAtomic(&ni_flag);
	}

	static std::atomic_flag& GetAtomicFlagNI() noexcept
	{
		return ni_flag;
	}

protected:
	HLVM_CACHE_ALIGN HLVM_INLINE_VAR HLVM_STATIC_VAR std::atomic_flag ni_flag{ 0 };
};

/**
 * @class FAtomicFlagNC
 * @brief 一个具有非复制的原子标志类, can be used by macro ATOMIC_LOCK_GUARD
 */
class FAtomicFlagNC
{
public:
	NOCOPYMOVE(FAtomicFlagNC);

	// @brief Lock/Unlock guard for class that inherit FAtomicFlagNC
#define LOCK_GUARD_NC()                                          \
	FAtomicLockGuard TOKENPASTE2LINE(__lock_guard_nc_)(nc_flag); \
	HLVM_ATOMIC_THREAD_FENCE()

	FAtomicFlagNC() = default;

	void Lock() const _HLVM_LOCK_NOEXCEPT;
	void Unlock() const noexcept;

	std::atomic_flag& GetAtomicFlagNC() noexcept
	{
		return nc_flag;
	}

protected:
	mutable std::atomic_flag nc_flag{ 0 };

private:
#if _HLVM_ATOMIC_LOCK_ENABLE_PADDING
	PADDING(HLVM_CACHE_LINE_SIZE - sizeof(std::atomic_flag));
#endif
};

/**
 * @class FAtomicFlag
 * @brief 一个通常的的原子标志类, can be used by macro ATOMIC_LOCK_GUARD
 */
class FAtomicFlag
{
public:
	// @brief Lock/Unlock guard for class that inherit FAtomicFlag
#define LOCK_GUARD()                                          \
	FAtomicLockGuard TOKENPASTE2LINE(__lock_guard_m_)(mFlag); \
	HLVM_ATOMIC_THREAD_FENCE()

	FAtomicFlag() noexcept = default;
	~FAtomicFlag() noexcept = default;

	FAtomicFlag(const FAtomicFlag&) noexcept
		: mFlag{ 0 }
	{
		// Trivial
	}

	FAtomicFlag(FAtomicFlag&&) noexcept
		: mFlag{ 0 }
	{
		// Trivial
	}

	FAtomicFlag& operator=(const FAtomicFlag&) noexcept
	{
		// Trivial
		return *this;
	}

	FAtomicFlag& operator=(FAtomicFlag&&) noexcept
	{
		// Trivial
		return *this;
	}

	void Lock() const _HLVM_LOCK_NOEXCEPT;
	void Unlock() const noexcept;

	std::atomic_flag& GetAtomicFlag() noexcept
	{
		return mFlag;
	}

protected:
	mutable std::atomic_flag mFlag{ 0 };

private:
#if _HLVM_ATOMIC_LOCK_ENABLE_PADDING
	PADDING(HLVM_CACHE_LINE_SIZE - sizeof(std::atomic_flag));
#endif
};

/**
 * @class FRecursiveAtomicFlag
 * @brief 一个允许同一线程内无需竞争锁的原子标志类
 */
class FRecursiveAtomicFlag
{
public:
	// @brief Lock/Unlock guard for class that inherit FRecursiveAtomicFlag
#define LOCK_GUARD_RECURSIVE()                                                                                                                                                        \
	TScopedVariable<std::function<void()>, std::function<void()>> TOKENPASTE2LINE(__lock_guard_recursive_)([this]() -> void { this->Lock(); }, [this]() -> void { this->Unlock(); }); \
	HLVM_ATOMIC_THREAD_FENCE()

	FRecursiveAtomicFlag() noexcept = default;
	~FRecursiveAtomicFlag() noexcept = default;

	FRecursiveAtomicFlag(const FRecursiveAtomicFlag&) noexcept
		: mFlag{ 0 }
	{
		// Trivial
	}

	FRecursiveAtomicFlag(FRecursiveAtomicFlag&&) noexcept
		: mFlag{ 0 }
	{
		// Trivial
	}

	FRecursiveAtomicFlag& operator=(const FRecursiveAtomicFlag&) noexcept
	{
		// Trivial
		return *this;
	}
	FRecursiveAtomicFlag& operator=(FRecursiveAtomicFlag&&) noexcept
	{
		// Trivial
		return *this;
	}

	void Lock() const _HLVM_LOCK_NOEXCEPT;
	void Unlock() const noexcept;

protected:
	mutable std::atomic_flag		  mFlag{ 0 };
	mutable TUINT64					  mOwnerTid{ 0 };
	mutable std::atomic_uint_fast32_t mCount = 0;

private:
#if _HLVM_ATOMIC_LOCK_ENABLE_PADDING
	PADDING(HLVM_CACHE_LINE_SIZE - sizeof(std::atomic_flag) - sizeof(std::thread::id) - sizeof(std::atomic_uint_fast32_t));
#endif
};

/**
 * Define 2 rival groups, threads from only one rival group could enter the critical section
 * This is useful for the parallelism of excluding reader-writer from each other but accesses within each group are shared.
 * For example, ECS system read and write to the same underlying components array requires exclusive read or write.
 * But read or write can be parallel within each domain.
 */
class FRWRivalLock
{
public:
	enum Group
	{
		Read = 0,
		Write = 1,
		NUM_GROUPS = 2
	};

	NOCOPYMOVE(FRWRivalLock);
	FRWRivalLock() = default;

	void LockRV(FRWRivalLock::Group group) const _HLVM_LOCK_NOEXCEPT;
	void UnlockRV() const noexcept;

private:
	HLVM_CACHE_ALIGN mutable TAtomicPointer<Group*> mCurrentGroupPtr{ nullptr };
	Group											mGroups[NUM_GROUPS]{ Read, Write };
	mutable std::atomic_uint_fast32_t				mProgramCounter{ 0 };
};

// Conditionally apply rival lock. If not enabled, rival lock would not take actual effect.
template <typename TRival>
struct RivialLockGuardCond
{
	NOCOPYMOVE(RivialLockGuardCond);
	RivialLockGuardCond() = delete;

	explicit RivialLockGuardCond(TRival& flag, TRival::Group group, bool enabled = true)
		: mLock(&flag), mEnabled(enabled)
	{
		if (mEnabled)
		{
			mLock->LockRV(group);
		}
	}

	~RivialLockGuardCond()
	{
		if (mEnabled)
		{
			mLock->UnlockRV();
		}
	}

private:
	TRival* mLock;
	BIT_FLAG(mEnabled);
};

//#define LOCK_GUARD_RWRival(lock, group, ...)                                                              \
//	RivialLockGuardCond<FRWRivalLock> TOKENPASTE2LINE(__lock_guard_rwrival_)(lock, group, ##__VA_ARGS__); \
//	HLVM_ATOMIC_THREAD_FENCE()

/**
 * Similar to FRWRivalLock, but it is not a rival lock, all readers could enter the critical section,
 * but writer is exclusive to only one thread. For example, reading a global struct can be parallel
 * but updating the same global struct is exclusive.
 */
class FRWLock
{
public:
	enum Group
	{
		Read = 0,
		Write = 1,
		NUM_GROUPS = 2
	};

	NOCOPYMOVE(FRWLock);
	FRWLock() = default;

	void LockRV(FRWLock::Group group) const _HLVM_LOCK_NOEXCEPT;
	void UnlockRV() const noexcept;

private:
	HLVM_CACHE_ALIGN mutable TAtomicPointer<Group*> mCurrentGroupPtr{ nullptr };
	Group											mGroups[NUM_GROUPS]{ Read, Write };
	mutable std::atomic_uint_fast32_t				mProgramCounter{ 0 };
};

#define LOCK_GUARD_RW(lock, group, ...)                                                         \
	RivialLockGuardCond<FRWLock> TOKENPASTE2LINE(__lock_guard_rw_)(lock, group, ##__VA_ARGS__); \
	HLVM_ATOMIC_THREAD_FENCE()

#if _HLVM_ATOMIC_LOCK_ENABLE_PADDING
	#pragma clang diagnostic pop
#endif
#undef _HLVM_ATOMIC_LOCK_ENABLE_PADDING

/*
 * Generic Critical Section as an Atomic Flag
 */
using FCriticalSection = FAtomicFlag;
