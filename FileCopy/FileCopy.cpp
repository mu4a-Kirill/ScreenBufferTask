#include <Windows.h>
#include <stdio.h>
#include <string.h>

/// <summary>Размер буфера копирования.</summary>
#define COPY_BUFFER_SIZE 4096

/// <summary>
/// Копирует содержимое одного файла на стандартное устройство вывода.
/// </summary>
/// <param name="fileName">Имя копируемого файла.</param>
/// <param name="hOut">Дескриптор стандартного вывода.</param>
/// <param name="suppressErrors">Подавлять ли сообщения об ошибках (параметр -s).</param>
/// <returns>0 при успехе, 1 в случае ошибки.</returns>
static int CopyFileToStdout(const char* fileName, HANDLE hOut, int suppressErrors)
{
	/// <summary>Открытие файла на чтение.</summary>
	HANDLE hFile = CreateFileA(fileName, GENERIC_READ, FILE_SHARE_READ, NULL,
		OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE)
	{
		if (!suppressErrors)
			fprintf(stderr, "FileCopy: %s: файл не найден или недоступен (код %lu).\n",
				fileName, GetLastError());
		return 1;
	}

	/// <summary>Чтение файла блоками и запись каждого блока на стандартный вывод.</summary>
	char buffer[COPY_BUFFER_SIZE];
	DWORD bytesRead = 0;
	while (ReadFile(hFile, buffer, sizeof(buffer), &bytesRead, NULL) && bytesRead > 0)
	{
		DWORD totalWritten = 0;
		while (totalWritten < bytesRead)
		{
			DWORD written = 0;
			if (!WriteFile(hOut, buffer + totalWritten, bytesRead - totalWritten, &written, NULL)
				|| written == 0)
			{
				fprintf(stderr, "FileCopy: ошибка записи на стандартный вывод.\n");
				CloseHandle(hFile);
				return 1;
			}
			totalWritten += written;
		}
	}

	CloseHandle(hFile);
	return 0;
}

/// <summary>
/// Копирует один или несколько заданных файлов на стандартное устройство вывода.
/// Параметр -s подавляет сообщения об ошибках для несуществующих файлов.
/// </summary>
/// <param name="argc">Количество аргументов командной строки.</param>
/// <param name="argv">[-s] файл1 [файл2 ...].</param>
/// <returns>0, если все файлы скопированы; 1, если были ошибки.</returns>
int main(int argc, char* argv[])
{
	/// <summary>Включение UTF-8 для корректного вывода русских сообщений.</summary>
	SetConsoleOutputCP(CP_UTF8);

	/// <summary>Разбор параметра -s.</summary>
	int suppressErrors = 0;
	int firstFile = 1;
	if (argc > 1 && strcmp(argv[1], "-s") == 0)
	{
		suppressErrors = 1;
		firstFile = 2;
	}

	/// <summary>Проверка наличия хотя бы одного имени файла.</summary>
	if (firstFile >= argc)
	{
		fprintf(stderr, "Использование: FileCopy.exe [-s] файл1 [файл2 ...]\n");
		return 1;
	}

	/// <summary>Получение дескриптора стандартного устройства вывода.</summary>
	HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
	if (hOut == INVALID_HANDLE_VALUE)
	{
		fprintf(stderr, "FileCopy: ошибка получения стандартного вывода.\n");
		return 1;
	}

	/// <summary>Последовательное копирование всех указанных файлов.</summary>
	int status = 0;
	for (int i = firstFile; i < argc; ++i)
	{
		if (CopyFileToStdout(argv[i], hOut, suppressErrors) != 0)
			status = 1;
	}

	return status;
}
