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
		struct ISystemStarter : CBase
		{
			virtual ~ISystemStarter() = default;

			inline static SGuid GUID()
			{
				return { 0xf231c2ec, 0x122f, 0x47cb, { 0x92, 0x62, 0x87, 0xf4, 0x82, 0xb6, 0xb5, 0x22 } };
			}
		};
	}
}

