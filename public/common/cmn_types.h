/*
*  Copyright (c) BytesForge 2022-2026. All rights reserved.
*
*  This file is part of the "Krystallic Engine" project and is considered confidential.
*
*  Authors: @leopard-bf187 & @yorunikakeru4
*
*  Description: Common API types declarations and definitions 
*
*  Date: 02.06.2026
*/

#pragma once

#include "../pch.h"
#include "../base.h"
#include "cmn_enums.h"

#define COMMON_API_VERSION_MAJOR 0x01
#define COMMON_API_VERSION_MINOR 0x02
#define COMMON_API_VERSION_PATCH 0x00

namespace krystallic
{
    namespace Common
    {
        typedef uint32 ThreadID;

        struct IAsyncCallback;
        struct IAsynchronous;
        struct IAsyncOperation;
        struct IBuffer;
        struct ICancallable;
        struct IAllocator;
        struct IDispatcher;
        struct IEvent;
        struct IEventListener;
        struct IEventManager;
        struct IEventPool;
        struct IExecutor;
        struct IInputStream;
        struct IOutputStream;
        struct IProgressable;
        struct ISerializable;
        struct ISerializer;
        struct IStreamable;
        struct ITask;
        struct IWaitable;
        struct IError;

        struct STaskDesc
        {
            const char* name;
            void*       userData;
        };

        struct SEventPoolSlot
        {
            uint index = ~0u;
            void* eventObjPtr = nullptr;
            bool constructed = false;

            template<typename T> T* Cast()
            {
                return static_cast<T*>(eventObjPtr);
            }

            template<typename T, typename... Args> bool Construct(Args&&... args)
            {
                if (!eventObjPtr || constructed)
                    return false;

                new (eventObjPtr) T(std::forward<Args>(args)...);
                constructed = true;

                return true;
            }

            template<typename T> void Destroy()
            {
                if (!constructed)
                    return;

                Cast<T>()->~T();
                constructed = false;
            }
        };

        struct SEventQueueNode
        {
            dword listenerID = ~0u;
            dword eventID = ~0u;
            uint eventObjIndexInPool = ~0u;

            void Invalidate()
            {
                listenerID = ~0u;
                eventID = ~0u;
                eventObjIndexInPool = ~0u;
            }

            bool IsValid() const
            {
                return eventID != ~0u;
            }
        };

    } // namespace Common
} // namespace krystallic
