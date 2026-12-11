PathTraceGIPass 
Initiailize
    Sampler
    Buffer for View constants
    TLAS
    GBuffer
    Output,Accum,Display Texture
    ReadBack texture by staging

    GI Initiailize
    Temporal accumulation and tonemapping
    Exposure
    create commandlist

Animate
    Update FPS and write into window title

Render
    get current FB
    commandlist open
    GI pass Desc, bind GBuffer, TLAS
    GI pass dispatch ray
    commandlist update accumate constants
    commandlist set acuumlate buffer state as compuate state
    commandlist dispatch rays for compuate
    blit display texture to frambuffer
