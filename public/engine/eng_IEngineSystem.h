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
		struct IEngineSystem : CBase
		{
			virtual ~IEngineSystem() = default;

			inline static SGuid GUID()
			{
				return { 0x55afb137, 0xb8ac, 0x4387, { 0xb9, 0xcf, 0x95, 0xfe, 0xa7, 0xc5, 0x1a, 0x35 } };
			}
		};
	}
}

