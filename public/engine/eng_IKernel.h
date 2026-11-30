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
		struct IKernel : CBase
		{
			virtual ~IKernel() = default;

			inline static SGuid GUID()
			{
				return { 0xd4203f05, 0x48dd, 0x4365, { 0x8a, 0x3a, 0x55, 0xf6, 0x4, 0x6b, 0xf5, 0xe7 } };
			}
		};
	}
}

