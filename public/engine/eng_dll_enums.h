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


namespace krystallic
{
	namespace Engine
	{
		enum EGameType
		{
			GAME_TYPE_SINGLEPLAYER,
			GAME_TYPE_MULTIPLAYER,
			GAME_TYPE_BOTH,
			GAME_TYPE_DEDICATED_SERVER,
		};

		enum EGameBuildConfiguration
		{
			GAME_BUILD_CONF_DEBUG,
			GAME_BUILD_CONF_CHECKED,
			GAME_BUILD_CONF_RELEASE,
		};

		enum EGamePlatform
		{
			GAME_PLATFORM_WIN32,
			GAME_PLATFORM_WIN64,
			GAME_PLATFORM_WINARM64,
			GAME_PLATFORM_LINUX64,
			GAME_PLATFORM_LINUXARM64,
			GAME_PLATFORM_ANDROIDX86,
			GAME_PLATFORM_ANDROIDX64,
			GAME_PLATFORM_ANDROIDARM7,
			GAME_PLATFORM_ANDROIDARM64,
		};
	}
}

