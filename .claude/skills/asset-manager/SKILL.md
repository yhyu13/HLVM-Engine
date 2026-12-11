-## FAssetLoader Singleton Pattern

**Context**: Document the HLVM-style singleton used to orchestrate asset loading, with a clear async lifecycle, deduplication strategy, and path normalization considerations.

**Code**:
```cpp
// HLVM-style pseudo-implementation illustrating the AssetLoader singleton
class FAsset; // forward declare asset type
class ILoader {
public:
    virtual ~ILoader() = default;
    virtual void Load() = 0; // perform load (sync or async)
};

class SyncLoader : public ILoader {
public:
    void Load() override {
        // immediate blocking load of Path -> FAsset
    }
};

class AsyncLoader : public ILoader {
public:
    using AsyncCallback = TFunction<void(TSharedPtr<FAsset>)>;
    AsyncCallback OnLoaded; // invoked on main thread when asset is ready
    void Load() override {
        // schedule heavy work on worker thread pool; on completion call OnLoaded(asset) on main thread
    }
};

class FAssetLoader {
public:
    // Singleton accessor
    static FAssetLoader& Get() {
        static FAssetLoader Instance;
        return Instance;
    }

    // Disallow direct construction/assignment
    FAssetLoader(const FAssetLoader&) = delete;
    FAssetLoader& operator=(const FAssetLoader&) = delete;

    // Async entry-point; returns immediately with a handle to the eventual asset
    TSharedPtr<FAsset> LoadAssetAsync(const FString& Path, TSharedPtr<ILoader> Loader);

private:
    FAssetLoader() = default;
    // Deduplication stores
    TMap<FString, TSharedPtr<FAsset>> Loaded; // already loaded assets
    TMap<FString, TSharedFuture<TSharedPtr<FAsset>>> InFlight; // in-flight loads (dedupe racing loads)
    TQueue<TSharedPtr<ILoader>> Queue; // conceptual work queue
    void ProcessQueue();
    void Complete(const FString& Path, TSharedPtr<FAsset> Asset);
};
```

**Common Mistake**: 
- ❌ Creating a new loader every time and reloading the same asset from scratch
- ✅ Reuse in-flight or loaded asset to deduplicate concurrent requests

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test` (use existing test if TestAssetLoader doesn't exist)

**Evidence**: File:Engine/Source/Runtime/AssetManager/AssetLoader.h:1
```

**Async loading lifecycle diagram (text)**:
Start -> LoadAssetAsync(Path, Loader)
- If Path is already Loaded: return Loaded[Path]
- If Path is InFlight: attach to existing promise and await result
- Else: enqueue Loader; if AsyncLoader, schedule background task
- Background task completes: create FAsset, invoke Loader.OnLoaded on main thread
- Main thread callback updates Loaded[Path] and clears InFlight[Path]
- Caller receives a readiness signal via OnLoaded or by polling the returned handle

**Evidence**: Engine/Source/Runtime/Private/AssetManager/AssetLoader.cpp:128

**ILoader interface (SyncLoader/AsyncLoader)**:
```cpp
// HLVM-style interface excerpt (see AssetLoader.h for full class)
class ILoader {
public:
    virtual ~ILoader() = default;
    virtual void Load() = 0;
};
class SyncLoader : public ILoader {
public:
    void Load() override { /* synchronous path->asset resolution */ }
};
class AsyncLoader : public ILoader {
public:
    using AsyncCallback = TFunction<void(TSharedPtr<FAsset>)>;
    AsyncCallback OnLoaded; // main-thread callback after load completes
    void Load() override { /* schedule work; on completion, call OnLoaded on main thread */ }
};
```

**Common Mistake**:
- ❌ Mixing sync/async responsibilities in a single loader
- ✅ Use explicit ILoader subclasses to separate concerns and enable deduplication

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: Engine/Source/Runtime/Public/AssetManager/AssetLoader.h, Engine/Source/Runtime/Private/AssetManager/AssetLoader.cpp

**FPath API differences**:
- Normalize all input paths to a canonical form before caching
- Store absolute, normalized paths as dedupe keys; on Linux vs Windows handle separators via FPath helpers
- Be aware that Linux is case-sensitive; consider canonicalizing keys for cross-platform tests
- Prefer Path APIs (FPath or std::filesystem) over manual concatenation

Common Mistake**:
- ❌ Use raw, unnormalized Path strings as cache keys
- ✅ Normalize and canonicalize paths (e.g., Path.Normalize() / absolute) before dedupe

**Deduplication pattern**:
- Key maps by normalized Path: Loaded, InFlight
- If a request arrives for a loaded asset, return the existing pointer
- If a request arrives for an asset already in flight, attach a callback to the same promise
- On completion, move into Loaded and invoke any waiting callbacks on the main thread

**Evidence**: AssetManager dedupe notes in codebase
- ❌ Creating a new loader every time and reloading the same asset from scratch
- ✅ Reuse in-flight or loaded asset to deduplicate concurrent requests

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test` (use existing test if TestAssetLoader doesn't exist)

**Evidence**: File:Engine/Source/Runtime/AssetManager/AssetLoader.h:1
```

**Async loading lifecycle diagram (text)**:
Start -> LoadAssetAsync(Path, Loader)
- If Path is already Loaded: return Loaded[Path]
- If Path is InFlight: attach to existing promise and await result
- Else: enqueue Loader; if AsyncLoader, schedule background task
- Background task completes: create FAsset, invoke Loader.OnLoaded on main thread
- Main thread callback updates Loaded[Path] and clears InFlight[Path]
- Caller receives a readiness signal via OnLoaded or by polling the returned handle

**Evidence**: Engine/Source/Runtime/Private/AssetManager/AssetLoader.cpp:128

**ILoader interface (SyncLoader/AsyncLoader)**:
```cpp
// HLVM-style interface excerpt (see AssetLoader.h for full class)
class ILoader {
public:
    virtual ~ILoader() = default;
    virtual void Load() = 0;
};
class SyncLoader : public ILoader {
public:
    void Load() override { /* synchronous path->asset resolution */ }
};
class AsyncLoader : public ILoader {
public:
    using AsyncCallback = TFunction<void(TSharedPtr<FAsset>)>;
    AsyncCallback OnLoaded; // main-thread callback after load completes
    void Load() override { /* schedule work; on completion, call OnLoaded on main thread */ }
};
```

**Common Mistake**:
- ❌ Mixing sync/async responsibilities in a single loader
- ✅ Use explicit ILoader subclasses to separate concerns and enable deduplication

**Build Verification**: `./Build.sh --Config=Debug --Target=TestSceneGraphNode --Test`

**Evidence**: Engine/Source/Runtime/Public/AssetManager/AssetLoader.h, Engine/Source/Runtime/Private/AssetManager/AssetLoader.cpp

**FPath API differences**:
- Normalize all input paths to a canonical form before caching
- Store absolute, normalized paths as dedupe keys; on Linux vs Windows handle separators via FPath helpers
- Be aware that Linux is case-sensitive; consider canonicalizing keys for cross-platform tests
- Prefer Path APIs (FPath or std::filesystem) over manual concatenation

**Common Mistake**:
- ❌ Use raw, unnormalized Path strings as cache keys
- ✅ Normalize and canonicalize paths (e.g., Path.Normalize() / absolute) before dedupe

**Deduplication pattern**:
- Key maps by normalized Path: Loaded, InFlight
- If a request arrives for a loaded asset, return the existing pointer
- If a request arrives for an asset already in flight, attach a callback to the same promise
- On completion, move into Loaded and invoke any waiting callbacks on the main thread

**Evidence**: AssetManager dedupe notes in codebase
