#include "KHEngine/Core/Utility/Crash/CrashDump.h"
#include "KHEngine/Core/Utility/Log/Logger.h"
#include <dbghelp.h>
#include <strsafe.h>

#pragma comment(lib, "Dbghelp.lib")

namespace KHEngine
{
	namespace Core
	{
		namespace Utility
		{
			namespace Crash
			{
				LPTOP_LEVEL_EXCEPTION_FILTER CrashDump::sPreviousFilter = nullptr;

				void CrashDump::Install()
				{
					// 未処理例外フィルタを登録し、元のフィルタを復元用に退避
					sPreviousFilter = SetUnhandledExceptionFilter(ExportDump);
				}

				void CrashDump::Uninstall()
				{
					// 登録前の例外フィルタへ復元
					SetUnhandledExceptionFilter(sPreviousFilter);
				}

				LONG WINAPI CrashDump::ExportDump(EXCEPTION_POINTERS* exception)
				{
					// 現在時刻・プロセスID・スレッドIDから一意なダンプファイル名を生成
					SYSTEMTIME time;
					::GetLocalTime(&time);

					wchar_t filePath[MAX_PATH] = { 0 };
					::CreateDirectoryW(L"./Dumps", nullptr);
					StringCchPrintfW(filePath, MAX_PATH,
						L"./Dumps/%04d%02d%02d_%02d%02d%02d_pid%u_tid%u.dmp",
						time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond,
						::GetCurrentProcessId(), ::GetCurrentThreadId());

					// ミニダンプ出力先ファイルを作成
					HANDLE dumpFileHandle = ::CreateFileW(filePath, GENERIC_WRITE, FILE_SHARE_WRITE | FILE_SHARE_READ,
						nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);

					if (dumpFileHandle != INVALID_HANDLE_VALUE)
					{
						// 例外コンテキストを設定してミニダンプを書き出す
						MINIDUMP_EXCEPTION_INFORMATION info{};
						info.ThreadId = ::GetCurrentThreadId();
						info.ExceptionPointers = exception;
						info.ClientPointers = TRUE;

						BOOL ok = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), dumpFileHandle,
							MiniDumpNormal, &info, nullptr, nullptr);

						::CloseHandle(dumpFileHandle);

						if (ok)
						{
							// ログ出力用にUTF-16パスをUTF-8文字列へ変換
							int utf8Size = ::WideCharToMultiByte(CP_UTF8, 0, filePath, -1, nullptr, 0, nullptr, nullptr);
							std::string path;
							if (utf8Size > 1)
							{
								path.resize(static_cast<size_t>(utf8Size - 1));
								::WideCharToMultiByte(CP_UTF8, 0, filePath, -1, path.data(), utf8Size, nullptr, nullptr);
							}
							Logger::Log(std::string("Crash dump written: ") + path);
						}
						else
						{
							Logger::Log("Failed to write crash dump.");
						}
					}
					else
					{
						Logger::Log("Failed to create dump file handle.");
					}

					// 例外処理完了としてOSへ制御を返す
					return EXCEPTION_EXECUTE_HANDLER;
				}
			}
		}
	}
}