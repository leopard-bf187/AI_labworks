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
		struct IEngine : CBase
		{
			virtual ~IEngine() = default;

			inline static SGuid GUID()
			{
				return { 0xc4060ce, 0x3c8a, 0x4e1a, { 0x8e, 0xa6, 0xad, 0x4c, 0xe6, 0x73, 0x30, 0x2a } };
			}
		};
	}
}

