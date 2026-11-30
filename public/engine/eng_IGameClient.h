/*
*  Copyright (c) BytesForge 2022-2026. All rights reserved.
*
*  This file is part of the "Krystallic Engine" project and is considered confidential.
*
*  Authors: @leopard-bf187
*
*  Description:
*
*  Date: 18.08.2026
*/


#pragma once


#include "eng_dll_types.h"


namespace krystallic
{
	namespace Engine
	{
		struct IGameClient : CBase
		{
			virtual ~IGameClient() = default;

			//virtual bool GetVersionString(Stdlib::String* outVersion);

			inline static SGuid GUID()
			{
				return { 0x59e03943, 0x9c98, 0x4abc, { 0xa6, 0xc4, 0xb5, 0xe9, 0x4a, 0x3f, 0x7a, 0x2f } };
			}
		};
	}
}

