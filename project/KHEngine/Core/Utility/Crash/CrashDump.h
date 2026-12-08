#pragma once
#include <Windows.h>

namespace KHEngine
{
	namespace Core
	{
		namespace Utility
		{
			namespace Crash
			{
				class CrashDump
				{
				public:
					// 起動時に一度インストール
					static void Install();

					// 終了時にアンインストール（任意）
					static void Uninstall();

				private:
					/// <summary>
					/// ExportDump処理を行う。
					/// </summary>
					/// <param name="exception">exception</param>
					/// <returns>処理結果の戻り値。</returns>
					static LONG WINAPI ExportDump(EXCEPTION_POINTERS* exception);
					static LPTOP_LEVEL_EXCEPTION_FILTER sPreviousFilter;
				};
			}
		}
	}
}