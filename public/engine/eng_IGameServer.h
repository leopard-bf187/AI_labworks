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
		struct IGameServer : CBase
		{
			virtual ~IGameServer() = default;

			inline static SGuid GUID()
			{
				return { 0x736672d0, 0xd7b8, 0x43bc, { 0xb2, 0x78, 0xa7, 0xf7, 0xb2, 0xcb, 0x65, 0x47 } };
			}
		};
	}
}

