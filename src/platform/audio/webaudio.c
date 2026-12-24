/* webaudio backend implementation copied from miniaudio. */

#ifdef MA_HAS_WEBAUDIO
#include <emscripten/emscripten.h>

/* Emscripten's inline JavaScript syntax uses extensions to standard C and C++. */
#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Wdollar-in-identifier-extension"
    #if __has_warning("-Wvariadic-macro-arguments-omitted")
        #pragma clang diagnostic ignored "-Wvariadic-macro-arguments-omitted"
    #else
        #pragma clang diagnostic ignored "-Wgnu-zero-variadic-macro-arguments"
    #endif
#endif

#ifndef MA_EMSCRIPTEN_MAJOR
    #if defined(__EMSCRIPTEN_MAJOR__)
        #define MA_EMSCRIPTEN_MAJOR __EMSCRIPTEN_MAJOR__
    #else
        #define MA_EMSCRIPTEN_MAJOR __EMSCRIPTEN_major__
    #endif
#endif
#ifndef MA_EMSCRIPTEN_MINOR
    #if defined(__EMSCRIPTEN_MINOR__)
        #define MA_EMSCRIPTEN_MINOR __EMSCRIPTEN_MINOR__
    #else
        #define MA_EMSCRIPTEN_MINOR __EMSCRIPTEN_minor__
    #endif
#endif
#ifndef MA_EMSCRIPTEN_TINY
    #if defined(__EMSCRIPTEN_TINY__)
        #define MA_EMSCRIPTEN_TINY __EMSCRIPTEN_TINY__
    #else
        #define MA_EMSCRIPTEN_TINY __EMSCRIPTEN_tiny__
    #endif
#endif

#if (MA_EMSCRIPTEN_MAJOR > 3) || (MA_EMSCRIPTEN_MAJOR == 3 && (MA_EMSCRIPTEN_MINOR > 1 || (MA_EMSCRIPTEN_MINOR == 1 && MA_EMSCRIPTEN_TINY >= 32)))
    #include <emscripten/webaudio.h>
    #define MA_SUPPORT_AUDIO_WORKLETS

    #if (MA_EMSCRIPTEN_MAJOR > 3) || (MA_EMSCRIPTEN_MAJOR == 3 && (MA_EMSCRIPTEN_MINOR > 1 || (MA_EMSCRIPTEN_MINOR == 1 && MA_EMSCRIPTEN_TINY >= 70)))
        #define MA_SUPPORT_AUDIO_WORKLETS_VARIABLE_BUFFER_SIZE
    #endif
#endif

#if defined(MA_ENABLE_AUDIO_WORKLETS) && defined(MA_SUPPORT_AUDIO_WORKLETS)
    #define MA_USE_AUDIO_WORKLETS
#endif

/* The thread stack size must be a multiple of 16. */
#ifndef MA_AUDIO_WORKLETS_THREAD_STACK_SIZE
#define MA_AUDIO_WORKLETS_THREAD_STACK_SIZE     131072
#endif

#if defined(MA_USE_AUDIO_WORKLETS)
#define MA_WEBAUDIO_LATENCY_HINT_BALANCED       "balanced"
#define MA_WEBAUDIO_LATENCY_HINT_INTERACTIVE    "interactive"
#define MA_WEBAUDIO_LATENCY_HINT_PLAYBACK       "playback"
#endif

static ma_bool32 ma_is_capture_supported__webaudio(void)
{
    return EM_ASM_INT({
        return (navigator.mediaDevices !== undefined && navigator.mediaDevices.getUserMedia !== undefined);
    }, 0) != 0; /* Must pass in a dummy argument for C99 compatibility. */
}

#ifdef __cplusplus
extern "C" {
#endif
void* EMSCRIPTEN_KEEPALIVE ma_malloc_emscripten(size_t sz, const ma_allocation_callbacks* pAllocationCallbacks)
{
    return ma_malloc(sz, pAllocationCallbacks);
}

void EMSCRIPTEN_KEEPALIVE ma_free_emscripten(void* p, const ma_allocation_callbacks* pAllocationCallbacks)
{
    ma_free(p, pAllocationCallbacks);
}

void EMSCRIPTEN_KEEPALIVE ma_device_process_pcm_frames_capture__webaudio(ma_device* pDevice, int frameCount, float* pFrames)
{
    ma_device_handle_backend_data_callback(pDevice, NULL, pFrames, (ma_uint32)frameCount);
}

void EMSCRIPTEN_KEEPALIVE ma_device_process_pcm_frames_playback__webaudio(ma_device* pDevice, int frameCount, float* pFrames)
{
    ma_device_handle_backend_data_callback(pDevice, pFrames, NULL, (ma_uint32)frameCount);
}
#ifdef __cplusplus
}
#endif

static ma_result ma_context_enumerate_devices__webaudio(ma_context* pContext, ma_enum_devices_callback_proc callback, void* pUserData)
{
    ma_bool32 cbResult = MA_TRUE;

    MA_ASSERT(pContext != NULL);
    MA_ASSERT(callback != NULL);

    /* Only supporting default devices for now. */

    /* Playback. */
    if (cbResult) {
        ma_device_info deviceInfo;
        MA_ZERO_OBJECT(&deviceInfo);
        ma_strncpy_s(deviceInfo.name, sizeof(deviceInfo.name), MA_DEFAULT_PLAYBACK_DEVICE_NAME, (size_t)-1);
        deviceInfo.isDefault = MA_TRUE;    /* Only supporting default devices. */
        cbResult = callback(pContext, ma_device_type_playback, &deviceInfo, pUserData);
    }

    /* Capture. */
    if (cbResult) {
        if (ma_is_capture_supported__webaudio()) {
            ma_device_info deviceInfo;
            MA_ZERO_OBJECT(&deviceInfo);
            ma_strncpy_s(deviceInfo.name, sizeof(deviceInfo.name), MA_DEFAULT_CAPTURE_DEVICE_NAME, (size_t)-1);
            deviceInfo.isDefault = MA_TRUE;    /* Only supporting default devices. */
            cbResult = callback(pContext, ma_device_type_capture, &deviceInfo, pUserData);
        }
    }

    return MA_SUCCESS;
}

static ma_result ma_context_get_device_info__webaudio(ma_context* pContext, ma_device_type deviceType, const ma_device_id* pDeviceID, ma_device_info* pDeviceInfo)
{
    MA_ASSERT(pContext != NULL);

    if (deviceType == ma_device_type_capture && !ma_is_capture_supported__webaudio()) {
        return MA_NO_DEVICE;
    }

    MA_ZERO_MEMORY(pDeviceInfo->id.webaudio, sizeof(pDeviceInfo->id.webaudio));

    /* Only supporting default devices for now. */
    (void)pDeviceID;
    if (deviceType == ma_device_type_playback) {
        ma_strncpy_s(pDeviceInfo->name, sizeof(pDeviceInfo->name), MA_DEFAULT_PLAYBACK_DEVICE_NAME, (size_t)-1);
    } else {
        ma_strncpy_s(pDeviceInfo->name, sizeof(pDeviceInfo->name), MA_DEFAULT_CAPTURE_DEVICE_NAME, (size_t)-1);
    }

    /* Only supporting default devices. */
    pDeviceInfo->isDefault = MA_TRUE;

    /* Web Audio can support any number of channels and sample rates. It only supports f32 formats, however. */
    pDeviceInfo->nativeDataFormats[0].flags      = 0;
    pDeviceInfo->nativeDataFormats[0].format     = ma_format_unknown;
    pDeviceInfo->nativeDataFormats[0].channels   = 0; /* All channels are supported. */
    pDeviceInfo->nativeDataFormats[0].sampleRate = EM_ASM_INT({
        try {
            var temp = new (window.AudioContext || window.webkitAudioContext)();
            var sampleRate = temp.sampleRate;
            temp.close();
            return sampleRate;
        } catch(e) {
            return 0;
        }
    }, 0);  /* Must pass in a dummy argument for C99 compatibility. */

    if (pDeviceInfo->nativeDataFormats[0].sampleRate == 0) {
        return MA_NO_DEVICE;
    }

    pDeviceInfo->nativeDataFormatCount = 1;

    return MA_SUCCESS;
}

static ma_result ma_device_uninit__webaudio(ma_device* pDevice)
{
    MA_ASSERT(pDevice != NULL);

    #if defined(MA_USE_AUDIO_WORKLETS)
    {
        EM_ASM({
            var device = window.miniaudio.get_device_by_index($0);

            if (device.streamNode !== undefined) {
                device.streamNode.disconnect();
                device.streamNode = undefined;
            }

            device.pDevice = undefined;
        }, pDevice->webaudio.deviceIndex);

        emscripten_destroy_web_audio_node(pDevice->webaudio.audioWorklet);
        emscripten_destroy_audio_context(pDevice->webaudio.audioContext);
    }
    #else
    {
        EM_ASM({
            var device = window.miniaudio.get_device_by_index($0);

            /* Make sure all nodes are disconnected and marked for collection. */
            if (device.scriptNode !== undefined) {
                device.scriptNode.onaudioprocess = function(e) {};  /* We want to reset the callback to ensure it doesn't get called after AudioContext.close() has returned. Shouldn't happen since we're disconnecting, but just to be safe... */
                device.scriptNode.disconnect();
                device.scriptNode = undefined;
            }

            if (device.streamNode !== undefined) {
                device.streamNode.disconnect();
                device.streamNode = undefined;
            }

            /*
            Stop the device. I think there is a chance the callback could get fired after calling this, hence why we want
            to clear the callback before closing.
            */
            device.webaudio.close();
            device.webaudio = undefined;
            device.pDevice = undefined;
        }, pDevice->webaudio.deviceIndex);
    }
    #endif

    /* Clean up the device on the JS side. */
    EM_ASM({
        window.miniaudio.untrack_device_by_index($0);
    }, pDevice->webaudio.deviceIndex);

    ma_free(pDevice->webaudio.pIntermediaryBuffer, &pDevice->pContext->allocationCallbacks);

    return MA_SUCCESS;
}

#if !defined(MA_USE_AUDIO_WORKLETS)
static ma_uint32 ma_calculate_period_size_in_frames_from_descriptor__webaudio(const ma_device_descriptor* pDescriptor, ma_uint32 nativeSampleRate, ma_performance_profile performanceProfile)
{
    /*
    There have been reports of the default buffer size being too small on some browsers. If we're using
    the default buffer size, we'll make sure the period size is bigger than our standard defaults.
    */
    ma_uint32 periodSizeInFrames;

    if (nativeSampleRate == 0) {
        nativeSampleRate = MA_DEFAULT_SAMPLE_RATE;
    }

    if (pDescriptor->periodSizeInFrames == 0) {
        if (pDescriptor->periodSizeInMilliseconds == 0) {
            if (performanceProfile == ma_performance_profile_low_latency) {
                periodSizeInFrames = ma_calculate_buffer_size_in_frames_from_milliseconds(33, nativeSampleRate);  /* 1 frame @ 30 FPS */
            } else {
                periodSizeInFrames = ma_calculate_buffer_size_in_frames_from_milliseconds(333, nativeSampleRate);
            }
        } else {
            periodSizeInFrames = ma_calculate_buffer_size_in_frames_from_milliseconds(pDescriptor->periodSizeInMilliseconds, nativeSampleRate);
        }
    } else {
        periodSizeInFrames = pDescriptor->periodSizeInFrames;
    }

    /* The size of the buffer must be a power of 2 and between 256 and 16384. */
    if (periodSizeInFrames < 256) {
        periodSizeInFrames = 256;
    } else if (periodSizeInFrames > 16384) {
        periodSizeInFrames = 16384;
    } else {
        periodSizeInFrames = ma_next_power_of_2(periodSizeInFrames);
    }

    return periodSizeInFrames;
}
#endif


#if defined(MA_USE_AUDIO_WORKLETS)
typedef struct
{
    ma_device* pDevice;
    const ma_device_config* pConfig;
    ma_device_descriptor* pDescriptorPlayback;
    ma_device_descriptor* pDescriptorCapture;
} ma_audio_worklet_thread_initialized_data;

static EM_BOOL ma_audio_worklet_process_callback__webaudio(int inputCount, const AudioSampleFrame* pInputs, int outputCount, AudioSampleFrame* pOutputs, int paramCount, const AudioParamFrame* pParams, void* pUserData)
{
    ma_device* pDevice = (ma_device*)pUserData;
    ma_uint32 frameCount;

    (void)paramCount;
    (void)pParams;

    /*
    The Emscripten documentation says that it'll always be 128 frames being passed in. Hard coding it like that feels
    like a very bad idea to me. Even if it's hard coded in the backend, the API and documentation should always refer
    to variables instead of a hard coded number. In any case, will follow along for the time being.

    Unfortunately the audio data is not interleaved so we'll need to convert it before we give the data to miniaudio
    for further processing.
    */
    if (pDevice->type == ma_device_type_playback) {
        frameCount = pDevice->playback.internalPeriodSizeInFrames;
    } else {
        frameCount = pDevice->capture.internalPeriodSizeInFrames;
    }

    /*
    If this is called by the device has not yet been started we need to return early, making sure we output silence to
    the output buffer.
    */
    if (ma_device_get_state(pDevice) != ma_device_state_started) {
        for (int i = 0; i < outputCount; i += 1) {
            MA_ZERO_MEMORY(pOutputs[i].data, pOutputs[i].numberOfChannels * frameCount * sizeof(float));
        }

        return EM_TRUE;
    }

    if (inputCount > 0) {
        /* Input data needs to be interleaved before we hand it to the client. */
        for (ma_uint32 iChannel = 0; iChannel < pDevice->capture.internalChannels; iChannel += 1) {
            for (ma_uint32 iFrame = 0; iFrame < frameCount; iFrame += 1) {
                pDevice->webaudio.pIntermediaryBuffer[iFrame*pDevice->capture.internalChannels + iChannel] = pInputs[0].data[frameCount*iChannel + iFrame];
            }
        }

        ma_device_process_pcm_frames_capture__webaudio(pDevice, frameCount, pDevice->webaudio.pIntermediaryBuffer);
    }

    if (outputCount > 0) {
        /* If it's a capture-only device, we'll need to output silence. */
        if (pDevice->type == ma_device_type_capture) {
            for (int i = 0; i < outputCount; i += 1) {
                MA_ZERO_MEMORY(pOutputs[i].data, pOutputs[i].numberOfChannels * frameCount * sizeof(float));
            }
        } else {
            ma_device_process_pcm_frames_playback__webaudio(pDevice, frameCount, pDevice->webaudio.pIntermediaryBuffer);

            /* We've read the data from the client. Now we need to deinterleave the buffer and output to the output buffer. */
            for (ma_uint32 iChannel = 0; iChannel < pDevice->playback.internalChannels; iChannel += 1) {
                for (ma_uint32 iFrame = 0; iFrame < frameCount; iFrame += 1) {
                    pOutputs[0].data[frameCount*iChannel + iFrame] = pDevice->webaudio.pIntermediaryBuffer[iFrame*pDevice->playback.internalChannels + iChannel];
                }
            }

            /*
            Just above we output data to the first output buffer. Here we just make sure we're putting silence into any
            remaining output buffers.
            */
            for (int i = 1; i < outputCount; i += 1) {  /* <-- Note that the counter starts at 1 instead of 0. */
                MA_ZERO_MEMORY(pOutputs[i].data, pOutputs[i].numberOfChannels * frameCount * sizeof(float));
            }
        }
    }

    return EM_TRUE;
}


static void ma_audio_worklet_processor_created__webaudio(EMSCRIPTEN_WEBAUDIO_T audioContext, EM_BOOL success, void* pUserData)
{
    ma_audio_worklet_thread_initialized_data* pParameters = (ma_audio_worklet_thread_initialized_data*)pUserData;
    EmscriptenAudioWorkletNodeCreateOptions audioWorkletOptions;
    int channels = 0;
    size_t intermediaryBufferSizeInFrames;
    int sampleRate;

    if (success == EM_FALSE) {
        pParameters->pDevice->webaudio.initResult = MA_ERROR;
        ma_free(pParameters, &pParameters->pDevice->pContext->allocationCallbacks);
        return;
    }

    /* The next step is to initialize the audio worklet node. */
    MA_ZERO_OBJECT(&audioWorkletOptions);

    /*
    The way channel counts work with Web Audio is confusing. As far as I can tell, there's no way to know the channel
    count from MediaStreamAudioSourceNode (what we use for capture)? The only way to have control is to configure an
    output channel count on the capture side. This is slightly confusing for capture mode because intuitively you
    wouldn't actually connect an output to an input-only node, but this is what we'll have to do in order to have
    proper control over the channel count. In the capture case, we'll have to output silence to its output node.
    */
    if (pParameters->pConfig->deviceType == ma_device_type_capture) {
        channels = (int)((pParameters->pDescriptorCapture->channels > 0) ? pParameters->pDescriptorCapture->channels : MA_DEFAULT_CHANNELS);
        audioWorkletOptions.numberOfInputs = 1;
    } else {
        channels = (int)((pParameters->pDescriptorPlayback->channels > 0) ? pParameters->pDescriptorPlayback->channels : MA_DEFAULT_CHANNELS);

        if (pParameters->pConfig->deviceType == ma_device_type_duplex) {
            audioWorkletOptions.numberOfInputs = 1;
        } else {
            audioWorkletOptions.numberOfInputs = 0;
        }
    }

    audioWorkletOptions.numberOfOutputs = 1;
    audioWorkletOptions.outputChannelCounts = &channels;


    /*
    Now that we know the channel count to use we can allocate the intermediary buffer. The
    intermediary buffer is used for interleaving and deinterleaving.
    */
    #if defined(MA_SUPPORT_AUDIO_WORKLETS_VARIABLE_BUFFER_SIZE)
    {
        intermediaryBufferSizeInFrames = (size_t)emscripten_audio_context_quantum_size(audioContext);
    }
    #else
    {
        intermediaryBufferSizeInFrames = 128;
    }
    #endif

    pParameters->pDevice->webaudio.pIntermediaryBuffer = (float*)ma_malloc(intermediaryBufferSizeInFrames * (ma_uint32)channels * sizeof(float), &pParameters->pDevice->pContext->allocationCallbacks);
    if (pParameters->pDevice->webaudio.pIntermediaryBuffer == NULL) {
        pParameters->pDevice->webaudio.initResult = MA_OUT_OF_MEMORY;
        ma_free(pParameters, &pParameters->pDevice->pContext->allocationCallbacks);
        return;
    }

    pParameters->pDevice->webaudio.audioWorklet = emscripten_create_wasm_audio_worklet_node(audioContext, "miniaudio", &audioWorkletOptions, &ma_audio_worklet_process_callback__webaudio, pParameters->pDevice);

    /* With the audio worklet initialized we can now attach it to the graph. */
    if (pParameters->pConfig->deviceType == ma_device_type_capture || pParameters->pConfig->deviceType == ma_device_type_duplex) {
        ma_result attachmentResult = (ma_result)EM_ASM_INT({
            var getUserMediaResult = 0;
            var audioWorklet = emscriptenGetAudioObject($0);
            var audioContext = emscriptenGetAudioObject($1);

            navigator.mediaDevices.getUserMedia({audio:true, video:false})
                .then(function(stream) {
                    audioContext.streamNode = audioContext.createMediaStreamSource(stream);
                    audioContext.streamNode.connect(audioWorklet);
                    audioWorklet.connect(audioContext.destination);
                    getUserMediaResult = 0;   /* 0 = MA_SUCCESS */
                })
                .catch(function(error) {
                    console.log("navigator.mediaDevices.getUserMedia Failed: " + error);
                    getUserMediaResult = -1;  /* -1 = MA_ERROR */
                });

            return getUserMediaResult;
        }, pParameters->pDevice->webaudio.audioWorklet, audioContext);

        if (attachmentResult != MA_SUCCESS) {
            ma_log_postf(ma_device_get_log(pParameters->pDevice), MA_LOG_LEVEL_ERROR, "Web Audio: Failed to connect capture node.");
            emscripten_destroy_web_audio_node(pParameters->pDevice->webaudio.audioWorklet);
            pParameters->pDevice->webaudio.initResult = attachmentResult;
            ma_free(pParameters, &pParameters->pDevice->pContext->allocationCallbacks);
            return;
        }
    }

    /* If it's playback only we can now attach the worklet node to the graph. This has already been done for the duplex case. */
    if (pParameters->pConfig->deviceType == ma_device_type_playback) {
        ma_result attachmentResult = (ma_result)EM_ASM_INT({
            var audioWorklet = emscriptenGetAudioObject($0);
            var audioContext = emscriptenGetAudioObject($1);
            audioWorklet.connect(audioContext.destination);
            return 0;   /* 0 = MA_SUCCESS */
        }, pParameters->pDevice->webaudio.audioWorklet, audioContext);

        if (attachmentResult != MA_SUCCESS) {
            ma_log_postf(ma_device_get_log(pParameters->pDevice), MA_LOG_LEVEL_ERROR, "Web Audio: Failed to connect playback node.");
            pParameters->pDevice->webaudio.initResult = attachmentResult;
            ma_free(pParameters, &pParameters->pDevice->pContext->allocationCallbacks);
            return;
        }
    }

    /* We need to update the descriptors so that they reflect the internal data format. Both capture and playback should be the same. */
    sampleRate = EM_ASM_INT({ return emscriptenGetAudioObject($0).sampleRate; }, audioContext);

    if (pParameters->pDescriptorCapture != NULL) {
        pParameters->pDescriptorCapture->format              = ma_format_f32;
        pParameters->pDescriptorCapture->channels            = (ma_uint32)channels;
        pParameters->pDescriptorCapture->sampleRate          = (ma_uint32)sampleRate;
        ma_channel_map_init_standard(ma_standard_channel_map_webaudio, pParameters->pDescriptorCapture->channelMap, ma_countof(pParameters->pDescriptorCapture->channelMap), pParameters->pDescriptorCapture->channels);
        pParameters->pDescriptorCapture->periodSizeInFrames  = intermediaryBufferSizeInFrames;
        pParameters->pDescriptorCapture->periodCount         = 1;
    }

    if (pParameters->pDescriptorPlayback != NULL) {
        pParameters->pDescriptorPlayback->format             = ma_format_f32;
        pParameters->pDescriptorPlayback->channels           = (ma_uint32)channels;
        pParameters->pDescriptorPlayback->sampleRate         = (ma_uint32)sampleRate;
        ma_channel_map_init_standard(ma_standard_channel_map_webaudio, pParameters->pDescriptorPlayback->channelMap, ma_countof(pParameters->pDescriptorPlayback->channelMap), pParameters->pDescriptorPlayback->channels);
        pParameters->pDescriptorPlayback->periodSizeInFrames = intermediaryBufferSizeInFrames;
        pParameters->pDescriptorPlayback->periodCount        = 1;
    }

    /* At this point we're done and we can return. */
    ma_log_postf(ma_device_get_log(pParameters->pDevice), MA_LOG_LEVEL_DEBUG, "AudioWorklets: Created worklet node: %d\n", pParameters->pDevice->webaudio.audioWorklet);
    pParameters->pDevice->webaudio.initResult = MA_SUCCESS;
    ma_free(pParameters, &pParameters->pDevice->pContext->allocationCallbacks);
}

static void ma_audio_worklet_thread_initialized__webaudio(EMSCRIPTEN_WEBAUDIO_T audioContext, EM_BOOL success, void* pUserData)
{
    ma_audio_worklet_thread_initialized_data* pParameters = (ma_audio_worklet_thread_initialized_data*)pUserData;
    WebAudioWorkletProcessorCreateOptions workletProcessorOptions;

    MA_ASSERT(pParameters != NULL);

    if (success == EM_FALSE) {
        ma_device* pDevice;

        pDevice = pParameters->pDevice;
        ma_free(pParameters, &pDevice->pContext->allocationCallbacks);
        pDevice->webaudio.initResult = MA_ERROR;
        return;
    }

    MA_ZERO_OBJECT(&workletProcessorOptions);
    workletProcessorOptions.name = "miniaudio"; /* I'm not entirely sure what to call this. Does this need to be globally unique, or does it need only be unique for a given AudioContext? */

    emscripten_create_wasm_audio_worklet_processor_async(audioContext, &workletProcessorOptions, ma_audio_worklet_processor_created__webaudio, pParameters);
}
#endif

static ma_result ma_device_init__webaudio(ma_device* pDevice, const ma_device_config* pConfig, ma_device_descriptor* pDescriptorPlayback, ma_device_descriptor* pDescriptorCapture)
{
    if (pConfig->deviceType == ma_device_type_loopback) {
        return MA_DEVICE_TYPE_NOT_SUPPORTED;
    }

    /* No exclusive mode with Web Audio. */
    if (((pConfig->deviceType == ma_device_type_playback || pConfig->deviceType == ma_device_type_duplex) && pDescriptorPlayback->shareMode == ma_share_mode_exclusive) ||
        ((pConfig->deviceType == ma_device_type_capture  || pConfig->deviceType == ma_device_type_duplex) && pDescriptorCapture->shareMode  == ma_share_mode_exclusive)) {
        return MA_SHARE_MODE_NOT_SUPPORTED;
    }

    /*
    With AudioWorklets we'll have just a single AudioContext. I'm not sure why I'm not doing this for ScriptProcessorNode so
    it might be worthwhile to look into that as well.
    */
    #if defined(MA_USE_AUDIO_WORKLETS)
    {
        EmscriptenWebAudioCreateAttributes audioContextAttributes;
        ma_audio_worklet_thread_initialized_data* pInitParameters;
        void* pStackBuffer;

        MA_ZERO_OBJECT(&audioContextAttributes);
        if (pConfig->performanceProfile == ma_performance_profile_conservative) {
            audioContextAttributes.latencyHint = MA_WEBAUDIO_LATENCY_HINT_PLAYBACK;
        } else {
            audioContextAttributes.latencyHint = MA_WEBAUDIO_LATENCY_HINT_INTERACTIVE;
        }

        /*
        In my testing, Firefox does not seem to capture audio data properly if the sample rate is set
        to anything other than 48K. This does not seem to be the case for other browsers. For this reason,
        if the device type is anything other than playback, we'll leave the sample rate as-is and let the
        browser pick the appropriate rate for us.
        */
        if (pConfig->deviceType == ma_device_type_playback) {
            audioContextAttributes.sampleRate = pDescriptorPlayback->sampleRate;
        } else {
            audioContextAttributes.sampleRate = 0;
        }

        /* It's not clear if this can return an error. None of the tests in the Emscripten repository check for this, so neither am I for now. */
        pDevice->webaudio.audioContext = emscripten_create_audio_context(&audioContextAttributes);

        /*
        With the context created we can now create the worklet. We can only have a single worklet per audio
        context which means we'll need to craft this appropriately to handle duplex devices correctly.
        */

        /*
        We now need to create a worker thread. This is a bit weird because we need to allocate our
        own buffer for the thread's stack. The stack needs to be aligned to 16 bytes. I'm going to
        allocate this on the heap to keep it simple.
        */
        pStackBuffer = ma_aligned_malloc(MA_AUDIO_WORKLETS_THREAD_STACK_SIZE, 16, &pDevice->pContext->allocationCallbacks);
        if (pStackBuffer == NULL) {
            emscripten_destroy_audio_context(pDevice->webaudio.audioContext);
            return MA_OUT_OF_MEMORY;
        }

        /* Our thread initialization parameters need to be allocated on the heap so they don't go out of scope. */
        pInitParameters = (ma_audio_worklet_thread_initialized_data*)ma_malloc(sizeof(*pInitParameters), &pDevice->pContext->allocationCallbacks);
        if (pInitParameters == NULL) {
            ma_aligned_free(pStackBuffer, &pDevice->pContext->allocationCallbacks);
            emscripten_destroy_audio_context(pDevice->webaudio.audioContext);
            return MA_OUT_OF_MEMORY;
        }

        pInitParameters->pDevice = pDevice;
        pInitParameters->pConfig = pConfig;
        pInitParameters->pDescriptorPlayback = pDescriptorPlayback;
        pInitParameters->pDescriptorCapture  = pDescriptorCapture;

        /*
        We need to flag the device as not yet initialized so we can wait on it later. Unfortunately all of
        the Emscripten WebAudio stuff is asynchronous.
        */
        pDevice->webaudio.initResult = MA_BUSY;
        {
            /*
            Web Audio teardown does not wait for all stack users to stop. Retain this allocation after
            handing it to Emscripten, including when initialization fails.
            */
            emscripten_start_wasm_audio_worklet_thread_async(pDevice->webaudio.audioContext, pStackBuffer, MA_AUDIO_WORKLETS_THREAD_STACK_SIZE, ma_audio_worklet_thread_initialized__webaudio, pInitParameters);
        }
        while (pDevice->webaudio.initResult == MA_BUSY) { emscripten_sleep(1); }    /* We must wait for initialization to complete. We're just spinning here. The emscripten_sleep() call is why we need to build with `-sASYNCIFY`. */

        /* Initialization is now complete. Descriptors were updated when the worklet was initialized. */
        if (pDevice->webaudio.initResult != MA_SUCCESS) {
            emscripten_destroy_audio_context(pDevice->webaudio.audioContext);
            return pDevice->webaudio.initResult;
        }

        /* We need to add an entry to the miniaudio.devices list on the JS side so we can do some JS/C interop. */
        pDevice->webaudio.deviceIndex = EM_ASM_INT({
            return window.miniaudio.track_device({
                webaudio: emscriptenGetAudioObject($0),
                state:    1, /* 1 = ma_device_state_stopped */
                pDevice: $1
            });
        }, pDevice->webaudio.audioContext, (ma_uintptr)pDevice);

        return MA_SUCCESS;
    }
    #else
    {
        /* ScriptProcessorNode. This path requires us to do almost everything in JS, but we'll do as much as we can in C. */
        ma_uint32 deviceIndex;
        ma_uint32 channels;
        ma_uint32 sampleRate;
        ma_uint32 periodSizeInFrames;

        /* The channel count will depend on the device type. If it's a capture, use its, otherwise use the playback side. */
        if (pConfig->deviceType == ma_device_type_capture) {
            channels = (pDescriptorCapture->channels  > 0) ? pDescriptorCapture->channels  : MA_DEFAULT_CHANNELS;
        } else {
            channels = (pDescriptorPlayback->channels > 0) ? pDescriptorPlayback->channels : MA_DEFAULT_CHANNELS;
        }

        /*
        When testing in Firefox, I've seen it where capture mode fails if the sample rate is changed to anything other than it's
        native rate. For this reason we're leaving the sample rate untouched for capture devices.
        */
        if (pConfig->deviceType == ma_device_type_playback) {
            sampleRate = pDescriptorPlayback->sampleRate;
        } else {
            sampleRate = 0; /* Let the browser decide when capturing. */
        }

        /* The period size needs to be a power of 2. */
        if (pConfig->deviceType == ma_device_type_capture) {
            periodSizeInFrames = ma_calculate_period_size_in_frames_from_descriptor__webaudio(pDescriptorCapture, sampleRate, pConfig->performanceProfile);
        } else {
            periodSizeInFrames = ma_calculate_period_size_in_frames_from_descriptor__webaudio(pDescriptorPlayback, sampleRate, pConfig->performanceProfile);
        }

        /* We need an intermediary buffer for doing interleaving and deinterleaving. */
        pDevice->webaudio.pIntermediaryBuffer = (float*)ma_malloc(periodSizeInFrames * channels * sizeof(float), &pDevice->pContext->allocationCallbacks);
        if (pDevice->webaudio.pIntermediaryBuffer == NULL) {
            return MA_OUT_OF_MEMORY;
        }

        deviceIndex = EM_ASM_INT({
            var deviceType = $0;
            var channels   = $1;
            var sampleRate = $2;
            var bufferSize = $3;
            var pIntermediaryBuffer = $4;
            var pDevice    = $5;

            if (typeof(window.miniaudio) === 'undefined') {
                return -1;  /* Context not initialized. */
            }

            var device = {};

            /* First thing we need is an AudioContext. */
            var audioContextOptions = {};
            if (deviceType == window.miniaudio.device_type.playback && sampleRate != 0) {
                audioContextOptions.sampleRate = sampleRate;
            }

            device.webaudio = new (window.AudioContext || window.webkitAudioContext)(audioContextOptions);
            device.webaudio.suspend();  /* The AudioContext must be created in a suspended state. */
            device.state = window.miniaudio.device_state.stopped;

            /*
            We need to create a ScriptProcessorNode. The channel situation is the same as the AudioWorklet path in that we
            need to specify an output and configure the channel count there.
            */
            var channelCountIn  = 0;
            var channelCountOut = channels;
            if (deviceType != window.miniaudio.device_type.playback) {
                channelCountIn  = channels;
            }

            device.scriptNode = device.webaudio.createScriptProcessor(bufferSize, channelCountIn, channelCountOut);

            /* The node processing callback. */
            device.scriptNode.onaudioprocess = function(e) {
                if (device.intermediaryBufferView == null || device.intermediaryBufferView.length == 0 || device.intermediaryBufferView.buffer !== HEAPF32.buffer) {
                    device.intermediaryBufferView = new Float32Array(HEAPF32.buffer, Number(pIntermediaryBuffer), bufferSize * channels);
                }

                /* Do the capture side first. */
                if (deviceType == window.miniaudio.device_type.capture || deviceType == window.miniaudio.device_type.duplex) {
                    /* The data must be interleaved before being processed miniaudio. */
                    for (var iChannel = 0; iChannel < channels; iChannel += 1) {
                        var inputBuffer = e.inputBuffer.getChannelData(iChannel);
                        var intermediaryBuffer = device.intermediaryBufferView;

                        for (var iFrame = 0; iFrame < bufferSize; iFrame += 1) {
                            intermediaryBuffer[iFrame*channels + iChannel] = inputBuffer[iFrame];
                        }
                    }

                    _ma_device_process_pcm_frames_capture__webaudio(pDevice, bufferSize, pIntermediaryBuffer);
                }

                if (deviceType == window.miniaudio.device_type.playback || deviceType == window.miniaudio.device_type.duplex) {
                    _ma_device_process_pcm_frames_playback__webaudio(pDevice, bufferSize, pIntermediaryBuffer);

                    for (var iChannel = 0; iChannel < e.outputBuffer.numberOfChannels; ++iChannel) {
                        var outputBuffer = e.outputBuffer.getChannelData(iChannel);
                        var intermediaryBuffer = device.intermediaryBufferView;

                        for (var iFrame = 0; iFrame < bufferSize; iFrame += 1) {
                            outputBuffer[iFrame] = intermediaryBuffer[iFrame*channels + iChannel];
                        }
                    }
                } else {
                    /* It's a capture-only device. Make sure the output is silenced. */
                    for (var iChannel = 0; iChannel < e.outputBuffer.numberOfChannels; ++iChannel) {
                        e.outputBuffer.getChannelData(iChannel).fill(0.0);
                    }
                }
            };

            /* Now we need to connect our node to the graph. */
            if (deviceType == window.miniaudio.device_type.capture || deviceType == window.miniaudio.device_type.duplex) {
                navigator.mediaDevices.getUserMedia({audio:true, video:false})
                    .then(function(stream) {
                        device.streamNode = device.webaudio.createMediaStreamSource(stream);
                        device.streamNode.connect(device.scriptNode);
                        device.scriptNode.connect(device.webaudio.destination);
                    })
                    .catch(function(error) {
                        console.log("Failed to get user media: " + error);
                    });
            }

            if (deviceType == window.miniaudio.device_type.playback) {
                device.scriptNode.connect(device.webaudio.destination);
            }

            device.pDevice = pDevice;

            return window.miniaudio.track_device(device);
        }, pConfig->deviceType, channels, sampleRate, periodSizeInFrames, (ma_uintptr)pDevice->webaudio.pIntermediaryBuffer, (ma_uintptr)pDevice);

        if (deviceIndex < 0) {
            return MA_FAILED_TO_OPEN_BACKEND_DEVICE;
        }

        pDevice->webaudio.deviceIndex = deviceIndex;

        /* Grab the sample rate from the audio context directly. */
        sampleRate = (ma_uint32)EM_ASM_INT({ return window.miniaudio.get_device_by_index($0).webaudio.sampleRate; }, deviceIndex);

        if (pDescriptorCapture != NULL) {
            pDescriptorCapture->format              = ma_format_f32;
            pDescriptorCapture->channels            = channels;
            pDescriptorCapture->sampleRate          = sampleRate;
            ma_channel_map_init_standard(ma_standard_channel_map_webaudio, pDescriptorCapture->channelMap, ma_countof(pDescriptorCapture->channelMap), pDescriptorCapture->channels);
            pDescriptorCapture->periodSizeInFrames  = periodSizeInFrames;
            pDescriptorCapture->periodCount         = 1;
        }

        if (pDescriptorPlayback != NULL) {
            pDescriptorPlayback->format             = ma_format_f32;
            pDescriptorPlayback->channels           = channels;
            pDescriptorPlayback->sampleRate         = sampleRate;
            ma_channel_map_init_standard(ma_standard_channel_map_webaudio, pDescriptorPlayback->channelMap, ma_countof(pDescriptorPlayback->channelMap), pDescriptorPlayback->channels);
            pDescriptorPlayback->periodSizeInFrames = periodSizeInFrames;
            pDescriptorPlayback->periodCount        = 1;
        }

        return MA_SUCCESS;
    }
    #endif
}

static ma_result ma_device_start__webaudio(ma_device* pDevice)
{
    MA_ASSERT(pDevice != NULL);

    EM_ASM({
        var device = window.miniaudio.get_device_by_index($0);
        device.webaudio.resume();
        device.state = window.miniaudio.device_state.started;
    }, pDevice->webaudio.deviceIndex);

    return MA_SUCCESS;
}

static ma_result ma_device_stop__webaudio(ma_device* pDevice)
{
    MA_ASSERT(pDevice != NULL);

    /*
    From the WebAudio API documentation for AudioContext.suspend():

        Suspends the progression of AudioContext's currentTime, allows any current context processing blocks that are already processed to be played to the
        destination, and then allows the system to release its claim on audio hardware.

    I read this to mean that "any current context processing blocks" are processed by suspend() - i.e. They they are drained. We therefore shouldn't need to
    do any kind of explicit draining.
    */
    EM_ASM({
        var device = window.miniaudio.get_device_by_index($0);
        device.webaudio.suspend();
        device.state = window.miniaudio.device_state.stopped;
    }, pDevice->webaudio.deviceIndex);

    ma_device__on_notification_stopped(pDevice);

    return MA_SUCCESS;
}

static ma_result ma_context_uninit__webaudio(ma_context* pContext)
{
    MA_ASSERT(pContext != NULL);
    MA_ASSERT(pContext->backend == ma_backend_webaudio);

    (void)pContext; /* Unused. */

    /* Remove the global miniaudio object from window if there are no more references to it. */
    EM_ASM({
        if (typeof(window.miniaudio) !== 'undefined') {
            window.miniaudio.unlock_event_types.map(function(event_type) {
                document.removeEventListener(event_type, window.miniaudio.unlock, true);
            });

            window.miniaudio.referenceCount -= 1;
            if (window.miniaudio.referenceCount === 0) {
                delete window.miniaudio;
            }
        }
    });

    return MA_SUCCESS;
}

static ma_result ma_context_init__webaudio(ma_context* pContext, const ma_context_config* pConfig, ma_backend_callbacks* pCallbacks)
{
    int resultFromJS;

    MA_ASSERT(pContext != NULL);

    (void)pConfig; /* Unused. */

    /* Here is where our global JavaScript object is initialized. */
    resultFromJS = EM_ASM_INT({
        if (typeof window === 'undefined' || (window.AudioContext || window.webkitAudioContext) === undefined) {
            return 0;   /* Web Audio not supported. */
        }

        if (typeof(window.miniaudio) === 'undefined') {
            window.miniaudio = {
                referenceCount: 0
            };

            /* Device types. */
            window.miniaudio.device_type = {};
            window.miniaudio.device_type.playback = $0;
            window.miniaudio.device_type.capture  = $1;
            window.miniaudio.device_type.duplex   = $2;

            /* Device states. */
            window.miniaudio.device_state = {};
            window.miniaudio.device_state.stopped = $3;
            window.miniaudio.device_state.started = $4;

            /* Device cache for mapping devices to indexes for JavaScript/C interop. */
            let miniaudio = window.miniaudio;
            miniaudio.devices = [];

            miniaudio.track_device = function(device) {
                /* Try inserting into a free slot first. */
                for (var iDevice = 0; iDevice < miniaudio.devices.length; ++iDevice) {
                    if (miniaudio.devices[iDevice] == null) {
                        miniaudio.devices[iDevice] = device;
                        return iDevice;
                    }
                }

                /* Getting here means there is no empty slots in the array so we just push to the end. */
                miniaudio.devices.push(device);
                return miniaudio.devices.length - 1;
            };

            miniaudio.untrack_device_by_index = function(deviceIndex) {
                /* We just set the device's slot to null. The slot will get reused in the next call to ma_track_device. */
                miniaudio.devices[deviceIndex] = null;

                /* Trim the array if possible. */
                while (miniaudio.devices.length > 0) {
                    if (miniaudio.devices[miniaudio.devices.length-1] == null) {
                        miniaudio.devices.pop();
                    } else {
                        break;
                    }
                }
            };

            miniaudio.untrack_device = function(device) {
                for (var iDevice = 0; iDevice < miniaudio.devices.length; ++iDevice) {
                    if (miniaudio.devices[iDevice] == device) {
                        return miniaudio.untrack_device_by_index(iDevice);
                    }
                }
            };

            miniaudio.get_device_by_index = function(deviceIndex) {
                return miniaudio.devices[deviceIndex];
            };

            miniaudio.unlock_event_types = (function(){
                return ['touchend', 'click'];
            })();

            miniaudio.unlock = function() {
                for(var i = 0; i < miniaudio.devices.length; ++i) {
                    var device = miniaudio.devices[i];
                    if (device != null &&
                        device.webaudio != null &&
                        device.state === miniaudio.device_state.started) {

                        device.webaudio.resume().then(() => {
                            _ma_device__on_notification_unlocked(device.pDevice);
                        },
                        (error) => {console.error("Failed to resume audiocontext", error);
                        });
                    }
                }
                miniaudio.unlock_event_types.map(function(event_type) {
                    document.removeEventListener(event_type, miniaudio.unlock, true);
                });
            };

            miniaudio.unlock_event_types.map(function(event_type) {
                document.addEventListener(event_type, miniaudio.unlock, true);
            });
        }

        window.miniaudio.referenceCount += 1;

        return 1;
    }, ma_device_type_playback, ma_device_type_capture, ma_device_type_duplex, ma_device_state_stopped, ma_device_state_started);

    if (resultFromJS != 1) {
        return MA_FAILED_TO_INIT_BACKEND;
    }

    pCallbacks->onContextInit             = ma_context_init__webaudio;
    pCallbacks->onContextUninit           = ma_context_uninit__webaudio;
    pCallbacks->onContextEnumerateDevices = ma_context_enumerate_devices__webaudio;
    pCallbacks->onContextGetDeviceInfo    = ma_context_get_device_info__webaudio;
    pCallbacks->onDeviceInit              = ma_device_init__webaudio;
    pCallbacks->onDeviceUninit            = ma_device_uninit__webaudio;
    pCallbacks->onDeviceStart             = ma_device_start__webaudio;
    pCallbacks->onDeviceStop              = ma_device_stop__webaudio;
    pCallbacks->onDeviceRead              = NULL;   /* Not needed because WebAudio is asynchronous. */
    pCallbacks->onDeviceWrite             = NULL;   /* Not needed because WebAudio is asynchronous. */
    pCallbacks->onDeviceDataLoop          = NULL;   /* Not needed because WebAudio is asynchronous. */

    return MA_SUCCESS;
}
#if defined(__clang__)
    #pragma clang diagnostic pop
#endif
#endif  /* MA_HAS_WEBAUDIO */
