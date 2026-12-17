#include <Windows.h>
#include <stdio.h>
#include <conio.h>
#include <string.h>

#define FILE_BUFFER_SIZE 65536


static void DemoAttributes(HANDLE hOut)
{
	printf("Часть 1. Атрибуты текста консоли \n");

	const char* text = "Каждая клетка этой строки имеет свой атрибут цвета";
	const int len = (int)strlen(text);

	WORD attrs[128];
	WORD palette[] = {
		FOREGROUND_RED | FOREGROUND_INTENSITY,
		FOREGROUND_GREEN | FOREGROUND_INTENSITY,
		FOREGROUND_BLUE | FOREGROUND_INTENSITY,
		FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY,
		FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY,
		FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY
	};
	for (int i = 0; i < len; ++i)
		attrs[i] = palette[i % (sizeof(palette) / sizeof(WORD))];

	COORD pos = { 0, 4 };
	DWORD attrsWritten = 0;
	if (!WriteConsoleOutputAttribute(hOut, attrs, len, pos, &attrsWritten))
	{
		fprintf(stderr, "Ошибка WriteConsoleOutputAttribute (код %lu): "
			"вывод перенаправлен, запускайте программу в консоли.\n", GetLastError());
		return;
	}

	DWORD charsWritten = 0;
	if (!WriteConsoleOutputCharacterA(hOut, text, len, pos, &charsWritten))
	{
		fprintf(stderr, "Ошибка WriteConsoleOutputCharacter (код %lu).\n", GetLastError());
		return;
	}

	WORD readAttrs[128] = { 0 };
	DWORD attrsRead = 0;
	if (!ReadConsoleOutputAttribute(hOut, readAttrs, len, pos, &attrsRead))
	{
		fprintf(stderr, "Ошибка ReadConsoleOutputAttribute (код %lu).\n", GetLastError());
		return;
	}

	printf("Записано атрибутов: %lu, прочитано обратно: %lu\n", attrsWritten, attrsRead);
	printf("Атрибут первой клетки строки: 0x%02X, последней: 0x%02X\n",
		readAttrs[0], readAttrs[attrsRead > 0 ? attrsRead - 1 : 0]);
	printf("Для просмотра цветной строки прокрутите консоль вверх до строки 5.\n\n");
}


static int ShowFileInNewBuffer(HANDLE hStdOut, const char* fileName)
{
	printf("Часть 2. Вывод файла в новый буфер экрана \n");

	HANDLE hFile = CreateFileA(fileName, GENERIC_READ, FILE_SHARE_READ, NULL,
		OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE)
	{
		fprintf(stderr, "Ошибка: файл \"%s\" не найден или недоступен (код %lu).\n",
			fileName, GetLastError());
		return 1;
	}
	char buffer[FILE_BUFFER_SIZE];
	DWORD bytesRead = 0;
	if (!ReadFile(hFile, buffer, sizeof(buffer) - 1, &bytesRead, NULL))
	{
		fprintf(stderr, "Ошибка чтения файла \"%s\" (код %lu).\n", fileName, GetLastError());
		CloseHandle(hFile);
		return 1;
	}
	buffer[bytesRead] = '\0';
	CloseHandle(hFile);

	HANDLE hNew = CreateConsoleScreenBuffer(GENERIC_READ | GENERIC_WRITE, 0, NULL,
		CONSOLE_TEXTMODE_BUFFER, NULL);
	if (hNew == INVALID_HANDLE_VALUE)
	{
		fprintf(stderr, "Ошибка создания нового буфера экрана (код %lu).\n", GetLastError());
		return 1;
	}

	SetConsoleTextAttribute(hNew, BACKGROUND_BLUE | FOREGROUND_RED |
		FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY);

	if (!SetConsoleActiveScreenBuffer(hNew))
	{
		fprintf(stderr, "Ошибка активации нового буфера экрана (код %lu).\n", GetLastError());
		CloseHandle(hNew);
		return 1;
	}

	DWORD written = 0;
	WriteConsoleA(hNew, buffer, bytesRead, &written, NULL);
	const char* hint = "\r\n\r\n Это НОВЫЙ буфер экрана. Нажмите любую клавишу для возврата";
	WriteConsoleA(hNew, hint, (DWORD)strlen(hint), &written, NULL);

	DWORD waited = 0;
	while (!_kbhit() && waited < 10000)
	{
		Sleep(100);
		waited += 100;
	}
	if (_kbhit())
		(void)_getch();

	SetConsoleActiveScreenBuffer(hStdOut);
	CloseHandle(hNew);
	printf("Возврат к исходному буферу экрана выполнен.\n");
	return 0;
}


int main(int argc, char* argv[])
{
	SetConsoleOutputCP(CP_UTF8);

	HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
	if (hOut == INVALID_HANDLE_VALUE)
	{
		fprintf(stderr, "Ошибка получения буфера экрана.\n");
		return 1;
	}

	DemoAttributes(hOut);

	if (argc >= 2)
	{
		return ShowFileInNewBuffer(hOut, argv[1]);
	}

	printf("Файл не задан: часть 2 (новый буфер экрана) пропущена.\n");
	printf("Использование: ScreenBuffer.exe <имя файла>\n");
	return 0;
}
