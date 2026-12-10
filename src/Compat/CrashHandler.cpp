// Not in the original game: on a crash, writes the exception and a symbolised call stack to the end of toy2.log and a
// minidump to toy2.dmp (open it in Visual Studio with toy2.pdb next to it). The stack needs toy2.pdb, which Debug and
// RelWithDebInfo builds have; without it only addresses are written.

#include "Compat/CrashHandler.h"

#include <windows.h>

#include <dbghelp.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#pragma comment(lib, "dbghelp")

namespace CrashHandler
{
	namespace
	{
		LONG WINAPI OnUnhandledException(EXCEPTION_POINTERS* exception)
		{
			static LONG s_handling;

			// A crash while handling one
			if (InterlockedExchange(&s_handling, 1))
				return EXCEPTION_CONTINUE_SEARCH;

			HANDLE process = GetCurrentProcess();
			HANDLE thread = GetCurrentThread();
			EXCEPTION_RECORD* record = exception->ExceptionRecord;
			CONTEXT context = *exception->ContextRecord;

			FILE* log = fopen("toy2.log", "a");

			if (log)
			{
				fprintf(log, "\nCRASH : exception 0x%08lX at 0x%08lX", record->ExceptionCode, (DWORD)(uintptr_t)record->ExceptionAddress);

				if (record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && record->NumberParameters >= 2)
					fprintf(log, " (%s 0x%08lX)", record->ExceptionInformation[0] == 1 ? "writing" : record->ExceptionInformation[0] == 8 ? "executing" : "reading",
							(DWORD)record->ExceptionInformation[1]);

				fprintf(log, "\nCRASH : eax=%08lX ebx=%08lX ecx=%08lX edx=%08lX esi=%08lX edi=%08lX ebp=%08lX esp=%08lX\n", context.Eax, context.Ebx, context.Ecx,
						context.Edx, context.Esi, context.Edi, context.Ebp, context.Esp);

				SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
				SymInitialize(process, 0, TRUE);

				STACKFRAME64 frame = {};
				frame.AddrPC.Offset = context.Eip;
				frame.AddrPC.Mode = AddrModeFlat;
				frame.AddrFrame.Offset = context.Ebp;
				frame.AddrFrame.Mode = AddrModeFlat;
				frame.AddrStack.Offset = context.Esp;
				frame.AddrStack.Mode = AddrModeFlat;

				for (int32_t depth = 0; depth < 48; depth++)
				{
					if (! StackWalk64(IMAGE_FILE_MACHINE_I386, process, thread, &frame, &context, 0, SymFunctionTableAccess64, SymGetModuleBase64, 0)
						|| ! frame.AddrPC.Offset)
						break;

					char symbolBuffer[sizeof(SYMBOL_INFO) + 256];
					SYMBOL_INFO* symbol = (SYMBOL_INFO*)symbolBuffer;
					memset(symbolBuffer, 0, sizeof(symbolBuffer));
					symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
					symbol->MaxNameLen = 255;

					DWORD64 symbolOffset = 0;
					DWORD lineOffset = 0;
					IMAGEHLP_LINE64 line = {};
					line.SizeOfStruct = sizeof(line);

					fprintf(log, "CRASH :   %08lX", (DWORD)frame.AddrPC.Offset);

					if (SymFromAddr(process, frame.AddrPC.Offset, &symbolOffset, symbol))
						fprintf(log, " %s+0x%lX", symbol->Name, (DWORD)symbolOffset);

					if (SymGetLineFromAddr64(process, frame.AddrPC.Offset, &lineOffset, &line))
						fprintf(log, " (%s:%lu)", line.FileName, line.LineNumber);

					fprintf(log, "\n");
				}

				SymCleanup(process);
			}

			HANDLE dump = CreateFileA("toy2.dmp", GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);

			if (dump != INVALID_HANDLE_VALUE)
			{
				MINIDUMP_EXCEPTION_INFORMATION info;
				info.ThreadId = GetCurrentThreadId();
				info.ExceptionPointers = exception;
				info.ClientPointers = FALSE;

				MiniDumpWriteDump(process, GetCurrentProcessId(), dump, (MINIDUMP_TYPE)(MiniDumpWithDataSegs | MiniDumpWithIndirectlyReferencedMemory), &info,
								  0, 0);
				CloseHandle(dump);

				if (log)
					fprintf(log, "CRASH : minidump written to toy2.dmp\n");
			}

			if (log)
				fclose(log);

			return EXCEPTION_CONTINUE_SEARCH;
		}
	}

	void Install() { SetUnhandledExceptionFilter(OnUnhandledException); }
}
