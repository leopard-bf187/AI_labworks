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
		struct IEngineSubsystem : CBase
		{
			virtual ~IEngineSubsystem() = default;

			inline static SGuid GUID()
			{
				return { 0x52366727, 0x2be6, 0x459f, { 0x93, 0x7f, 0x94, 0x91, 0x80, 0x83, 0xed, 0x7 } };
			}
		};
	}
}

