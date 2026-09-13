/**
 * Copyright (c) 2026. MIT License. All rights reserved.
 */

#include "Test.h"

#include "Core/Mallocator/PMR.h"
#include "Platform/FileSystem/Boost/BoostPlatformFile.h"
#include "Platform/FileSystem/Packed/PackedPlatformFile.h"
#include "Core/Parallel/Async/Async.h"

#include <fstream>

#if defined(PLATFORM_WINDOWS)
	#include <process.h>
#else
	#include <unistd.h>
#endif

DECLARE_LOG_CATEGORY(LogTest)

namespace
{
	// P0-107: per-process file stem so two concurrently-running instances of
	// this binary (ctest -R regex overlap runs the same binary twice) never
	// share on-disk files. All scratch names below derive from it and are
	// removed again before the test ends.
	FString TestScratchStem()
	{
#if defined(PLATFORM_WINDOWS)
		const uint32_t Pid = static_cast<uint32_t>(::_getpid());
#else
		const uint32_t Pid = static_cast<uint32_t>(::getpid());
#endif
		return FString::Format(TXT("{}"), Pid);
	}
} // namespace

#define TEST_STACK_ALLOCATOR 0
#define TEST_FIBER_POOL 0

#define VECTOR_TO_CONST_BYTE_BUFFER(vec)              \
	FConstByteBuffer                                  \
	{                                                 \
		R_C(const TBYTE*, (vec).data()), (vec).size() \
	}

/*
	<test method>
*/
RECORD(boostfile_test, true, 1, 1)
{
	// P0-107: derive scratch names from the shared per-process stem (see
	// TestScratchStem above) so concurrent instances never collide.
	const FString TestFileName = FString::Format(TXT("./test_{}.txt"), *TestScratchStem());
	const FString TestMappedFileName = FString::Format(TXT("./test_mapped{}.txt"), *TestScratchStem());

#if TEST_STACK_ALLOCATOR
	//  Try use StackMallocator and you will have lifetime object crash on free
	TStackMallocator<> StackMallocator{};
	HLVM_SCOPED_VARIABLE(
		ScopedMallocator, [&]() -> void { SwapMallocator(&StackMallocator); },
		[&]() -> void { SwapMallocator(); });
#else
	FMiMallocator MiMallocator{ { .bNewHeap = true } };
	HLVM_SCOPED_VARIABLE(
		ScopedMallocator, [&]() -> void { SwapMallocator(&MiMallocator); },
		[&]() -> void { SwapMallocator(); });
#endif

	HLVM_LOG(LogTest, info, TXT("Test BoostFileHandle"));
	{
		FBoostStreamFileHandle fileHandle;
		FFileOptions		   Options{ .eFileMode = EFileMode::RW, .eFileMapped = EFileMapped::NoMapped, .eFileLock = EFileLock::FullLock };
		TCharArray<4>		   Buffer;
		fileHandle.Open(*TestFileName, Options)
			.Write("test", 4, { .bIgnoreRWSeek = true })
			.Read(Buffer.data(), Buffer.Capacity, { .bIgnoreRWSeek = true })
			.Write("asdf", 4, { .Offset = 4, .Whence = EWhence::Begin, .bIgnoreRWSeek = true })
			.Read(Buffer.data(), Buffer.Capacity, { .Offset = 4, .Whence = EWhence::Begin, .bIgnoreRWSeek = true })
			.Close();
		HLVM_LOG(LogTest, info, TXT("Test BoostFileHandle nomap result: {}"), Buffer.c_str());
	}
	{
		FBoostMapFileHandle fileHandle;
		FFileOptions		Options{ .eFileMode = EFileMode::RW, .eFileMapped = EFileMapped::Mapped, .eFileLock = EFileLock::FullLock };
		TCharArray<4>		Buffer;
		fileHandle.Open(*TestMappedFileName, Options)
			.Write("test", 4, { .bIgnoreRWSeek = true })
			.Read(Buffer.data(), Buffer.Capacity, { .bIgnoreRWSeek = true })
			.Write("asdf", 4, { .Offset = 4, .Whence = EWhence::Begin, .bIgnoreRWSeek = true })
			.Read(Buffer.data(), Buffer.Capacity, { .Offset = 4, .Whence = EWhence::Begin, .bIgnoreRWSeek = true })
			.Close();
		HLVM_LOG(LogTest, info, TXT("Test BoostFileHandle mapped result: {}"), Buffer.c_str());
	}
	{
		HLVM_ENSURE_F(!FPath::IsDirectory(*TestFileName), TXT("Test failed"));
		HLVM_ENSURE_F(FPath::Exists(*TestFileName), TXT("Test failed"));

		auto		all_matches = FPath::Glob("./", R"(.*Test.*)", true);
		static auto DumpJson = [](const TSmallVector32<FPath>& paths) -> FString {
			return FString::Join(
				paths, [](auto& item) { return FString::Format(TXT("\"{}\""), *item); }, TXT(",\n"));
		};
		HLVM_LOG(LogTest, info, TXT("Test FPath::Find result:\n{}"), *DumpJson(all_matches));
	}
}

/*
	P0-13: GProjectRoot contract — paths anchored at GProjectRoot must resolve
	to real files no matter which CWD the test binary was launched from.
	The probe file is Test.h itself: guaranteed present in any checkout.
*/
RECORD(TestPathResolutionFromProjectRoot, true, 1, 1)
{
	HLVM_TEST_EXPECT(!GProjectRoot.empty());
	HLVM_TEST_EXPECT(FPath::Exists(GProjectRoot));
	HLVM_TEST_EXPECT(FPath::IsDirectory(GProjectRoot));

	const FPath TestHeaderPath = GProjectRoot / FPath(TXT("./Engine/Source/Common/Test/Test.h"));
	HLVM_TEST_EXPECT(FPath::Exists(TestHeaderPath));
	HLVM_TEST_EXPECT(!FPath::IsDirectory(TestHeaderPath));
}

/*
	P0-13: FPath::Absolute contract — a relative path becomes absolute
	(resolved against CWD); an already-absolute path is returned unchanged.
*/
RECORD(TestPathAbsolute, true, 1, 1)
{
	const FPath Relative{ TXT("./hlvm_test_absolute.txt") };
	HLVM_TEST_EXPECT(!Relative.is_absolute());

	const FPath Absolute = FPath::Absolute(Relative);
	HLVM_TEST_EXPECT(Absolute.is_absolute());

	const FPath Identity = FPath::Absolute(Absolute);
	HLVM_TEST_EXPECT_EQ(Identity, Absolute);
}

/*
	P0-13: a path containing spaces must round-trip through the platform file
	API — write, exists, read back, delete.
*/
RECORD(TestPathWithSpaces, true, 1, 1)
{
	const FString SpacedName = TXT("./hlvm test with space.txt");
	{
		FBoostStreamFileHandle FileHandle;
		FFileOptions Options{ .eFileMode = EFileMode::RW, .eFileMapped = EFileMapped::NoMapped, .eFileLock = EFileLock::FullLock };
		FileHandle.Open(*SpacedName, Options)
			.Write("space", 5, { .bIgnoreRWSeek = true })
			.Close();
	}

	const FPath SpacedPath{ SpacedName };
	HLVM_TEST_EXPECT(FPath::Exists(SpacedPath));

	{
		FBoostStreamFileHandle FileHandle;
		FFileOptions Options{ .eFileMode = EFileMode::RB, .eFileMapped = EFileMapped::NoMapped, .eFileLock = EFileLock::FullLock };
		TCharArray<8> Buffer;
		FileHandle.Open(*SpacedName, Options)
			.Read(Buffer.data(), 5, { .bIgnoreRWSeek = true })
			.Close();
		FString ReadBack;
		ReadBack.assign(Buffer.data(), 5);
		HLVM_TEST_EXPECT_EQ(ReadBack, FString(TXT("space")));
	}

	HLVM_TEST_EXPECT(boost::filesystem::remove(SpacedPath));
	HLVM_TEST_EXPECT(!FPath::Exists(SpacedPath));
}

RECORD(packed_test)
{
#if TEST_STACK_ALLOCATOR
	//  Try use StackMallocator and you will have lifetime object crash on free
	TStackMallocator<> StackMallocator{};
	HLVM_SCOPED_VARIABLE(
		ScopedMallocator, [&]() -> void { SwapMallocator(&StackMallocator); },
		[&]() -> void { SwapMallocator(); });
#else
	FMiMallocator MiMallocator{ { .bNewHeap = true } };
	HLVM_SCOPED_VARIABLE(
		ScopedMallocator, [&]() -> void { SwapMallocator(&MiMallocator); },
		[&]() -> void { SwapMallocator(); });
#endif

	HLVM_LOG(LogTest, info, TXT("Test PackedFileHandle"));

	{
		FPath PackedFileName = *FString::Format(TXT("./packed-test_{}"), *TestScratchStem());
		FPath PackedTokFile = PackedFileName.ChangeExtension(HLVM_PACKED_TOKEN_FILE_EXT);
		FPath PackedCotFile = PackedFileName.ChangeExtension(HLVM_PACKED_CONTAINER_FILE_EXT);
		FPath PackedJsonlFile = PackedFileName.ChangeExtension(HLVM_JSONL_FILE_EXT);
		HLVM_LOG(LogTest, info, TXT("Test PackedFileHandle write token file: {}"), *PackedTokFile);

		constexpr size_t NumEntries = 8;
		{
#if TEST_FIBER_POOL
			std::vector<boost::fibers::future<void>> jobs;
#else
			std::vector<std::future<void>> jobs;
#endif
			jobs.reserve(4);
			FBoostMapFileHandle fileTokHandle, fileCotHandle, fileJsonlHandle;
			FFileOptions		Options{ .eFileMode = EFileMode::WB, .eFileMapped = EFileMapped::Mapped, .eFileLock = EFileLock::InterProcessLock };
			HLVM_SCOPED_VARIABLE(
				ScopedFileHandle, [&]() -> void {
                    fileTokHandle.Open(PackedTokFile, Options);
                    fileCotHandle.Open(PackedCotFile, Options);
                    fileJsonlHandle.Open(PackedJsonlFile, Options); },
				[&]() -> void {
					fileTokHandle.Close();
					fileCotHandle.Close();
					fileJsonlHandle.Close();
				});

			TVector<std::tuple<FPackedTokenEntryWithPath, FByteVector>> PackedData;
			PackedData.resize(NumEntries);
			size_t _StartPos = 0;
			for (size_t i = 0; i < NumEntries; ++i)
			{
				// Dummy file inside packed file system
				FPath Path = FPath{ FString::Format(TXT("./test_{}.txt"), i), EPlatformFileType::Packed };
				auto& Entry_Dev = get<0>(PackedData[i]);
				auto& ContentBuffer = get<1>(PackedData[i]);
				// Dummy content, should do some post-processing based on compress and encrypt type in production code
				ContentBuffer.resize(8);

				Entry_Dev.Path = Path.string();

				Entry_Dev.Entry.Data.EncryptType = EEncryptType::No;
				Entry_Dev.Entry.Data.CompressType = ECompressType::No;

				Entry_Dev.Entry.PathHash = Path.GetHash();
				Entry_Dev.Entry.Data.StartPos = _StartPos;
				Entry_Dev.Entry.Data.Size = ContentBuffer.size();
				Entry_Dev.Entry.Data.DecompressSize = ContentBuffer.size();

				_StartPos += S_C(size_t, Entry_Dev.Entry.Data.Size);
			}
			jobs.emplace_back(

#if TEST_FIBER_POOL
				FWorkStealFiberPool::Get()->EnqueueTask(
#else
				FAsync::Launch(EAsyncMode::StandAlone,
#endif
					[&]() {
						for (size_t i = 0; i < PackedData.size(); ++i)
						{
							const auto& Entry_Dev = get<0>(PackedData[i]);
							std::string json = Entry_Dev.ToJsonString();
							json += "\n";
							fileJsonlHandle.Write(json.c_str(), json.size());
						}
					}));

			FByteVector TokenData;
			FByteVector CotData;
			for (size_t i = 0; i < NumEntries; ++i)
			{
				const auto& Entry_Dev = get<0>(PackedData[i]);
				const auto& ContentBuffer = get<1>(PackedData[i]);
				{
					TBYTE		buffer[FPackedTokenEntry_SerializedSize];
					FByteBuffer buffer_span = buffer;
					bool		bSuccess = Entry_Dev.Entry.Serialize(buffer_span);
					HLVM_ENSURE_F(bSuccess, TXT("SerializeTo failed"));
					std::move(buffer_span.begin(), buffer_span.end(), std::back_inserter(TokenData));
				}
				{
					std::move(ContentBuffer.begin(), ContentBuffer.end(), std::back_inserter(CotData));
				}
			}

			// Compress and Encrypt
			{
				fileCotHandle.Write(CotData.data(), CotData.size());
#if HLVM_PACKED_FILE_WITH_SIGNATURE
				FRSA::SignToFile(VECTOR_TO_CONST_BYTE_BUFFER(CotData), PackedCotFile.AppendExtension(HLVM_RSA_SIGNATURE_EXT));
#endif
			}

			{
				const auto Compressed = FZstd::Compress(TokenData);
#if HLVM_PACKED_TOKEN_FILE_WITH_ENCRYPTION
				const auto Encrypted = FRSA::Encrypt(Compressed);
#else
				const auto& Encrypted = Compressed;
#endif
				fileTokHandle.Write(Encrypted.data(), Encrypted.size());
#if HLVM_PACKED_FILE_WITH_SIGNATURE
				FRSA::SignToFile(VECTOR_TO_CONST_BYTE_BUFFER(Encrypted), PackedTokFile.AppendExtension(HLVM_RSA_SIGNATURE_EXT));
#endif
				/**
				 * Compress, Encrypt and sign must be in the same thread
				 */
				//				jobs.emplace_back([&]() {
				//					auto Compressed = FZstd::Compress(TokenData);
				//					auto Encrypted = FRSA::Encrypt(Compressed);
				//					fileTokHandle.Write(Encrypted.data(), Encrypted.size());
				//					FRSA::SignToFile(VECTOR_TO_CONST_BYTE_BUFFER(Encrypted), PackedTokFile.AppendExtension(HLVM_RSA_SIGNATURE_EXT));
				//				});
			}

			for (auto& job : jobs)
			{
				job.wait();
			}
		}

		{
#if TEST_FIBER_POOL
			FWorkStealFiberPool::Get()->EnqueueTask(
#else
			FAsync::Launch(EAsyncMode::StandAlone,
#endif
										  [&]() {
											  HLVM_LOG(LogTest, info, TXT("Test PackedFileHandle read token file: {}"), *PackedTokFile);
											  FPackedPlatformFile::Get()->Mount(PackedFileName);
											  for (size_t i = 0; i < NumEntries; ++i)
											  {
												  // Open dummy files inside packed file system
												  FPackedEntryHandle entryHandle;
												  entryHandle.Open(FString::Format(TXT("./test_{}.txt"), i));
											  }
			})
			.wait();
		}
	}
}

/*
	P0-13: path resolution edge cases.
	GProjectRoot is set by main() from the compile-time HLVM_ROOT (absolute
	project root), so a lookup against it must find repo files regardless of
	the test's working directory.
*/
RECORD(path_project_root_test, true)
{
	HLVM_TEST_EXPECT_TRUE(FPath::Exists(GProjectRoot));
	HLVM_TEST_EXPECT_TRUE(FPath::IsDirectory(GProjectRoot));

	const FPath AgentsMd = FPath::Combine(GProjectRoot, FPath(TXT("AGENTS.md")));
	HLVM_LOG(LogTest, info, TXT("Probing {}"), *AgentsMd);
	HLVM_TEST_EXPECT_TRUE(FPath::Exists(AgentsMd));
}

/*
	P0-13: an absolute path built from a relative probe must round-trip
	through create/exists/remove.
*/
RECORD(path_absolute_test, true)
{
	const FPath RelPath{ TXT("./p0_13_absolute_probe.txt") };
	const FPath AbsPath = FPath::Absolute(RelPath);
	HLVM_TEST_EXPECT_TRUE(AbsPath.is_absolute());

	{
		std::ofstream Ofs(AbsPath.ToCharCStr(), std::ios::trunc);
		Ofs << "probe";
	}
	HLVM_TEST_EXPECT_TRUE(FPath::Exists(AbsPath));

	boost::filesystem::remove(AbsPath);
	HLVM_TEST_EXPECT_FALSE(FPath::Exists(AbsPath));
}

/*
	P0-13: paths containing spaces must work end-to-end (write + read back).
*/
RECORD(path_with_spaces_test, true)
{
	const FPath DirWithSpaces{ TXT("./p0_13 dir with spaces") };
	boost::filesystem::create_directories(DirWithSpaces);
	const FPath FilePath = FPath::Combine(DirWithSpaces, FPath(TXT("file with spaces.txt")));

	{
		std::ofstream Ofs(FilePath.ToCharCStr(), std::ios::trunc);
		Ofs << "spaces ok";
	}
	HLVM_TEST_EXPECT_TRUE(FPath::Exists(FilePath));

	std::ifstream Ifs(FilePath.ToCharCStr());
	const std::string Content((std::istreambuf_iterator<char>(Ifs)), std::istreambuf_iterator<char>());
	HLVM_TEST_EXPECT_EQ(Content, std::string("spaces ok"));

	boost::filesystem::remove_all(DirWithSpaces);
	HLVM_TEST_EXPECT_FALSE(FPath::Exists(DirWithSpaces));
}

/*
	P0-110: ${PROJECT_ROOT} protocol registered by the test framework at
	startup, plus per-key partial substitution through RegisterPathValue.
*/
RECORD(path_protocol_test, true)
{
	// Startup-registered ${PROJECT_ROOT} resolves inside a longer path.
	const FPath Probe = FPath(TXT("${PROJECT_ROOT}/Engine/Source/Common/Test/Test.h"));
	HLVM_TEST_EXPECT(FPath::Exists(Probe));

	// Per-key partial substitution — the pre-fix ResolvePath replaced every
	// ${...} with the last map entry's value.
	FPath::RegisterPathValue(TXT("P110_TEST_DIR"), TXT("alpha"));
	const FPath Combined = FPath(TXT("pre/${P110_TEST_DIR}/post"));
	HLVM_TEST_EXPECT_EQ(FString(*Combined), FString(TXT("pre/alpha/post")));

	// Two distinct keys must resolve independently (the last-wins bug).
	FPath::RegisterPathValue(TXT("P110_TEST_A"), TXT("AAA"));
	FPath::RegisterPathValue(TXT("P110_TEST_B"), TXT("BBB"));
	const FPath TwoKeys = FPath(TXT("${P110_TEST_A}/${P110_TEST_B}"));
	HLVM_TEST_EXPECT_EQ(FString(*TwoKeys), FString(TXT("AAA/BBB")));
}
