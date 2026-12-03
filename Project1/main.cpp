#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <stdio.h>

#pragma comment (lib, "OpenGL32.lib") //Get the OpenGL library
#pragma comment (lib, "GLU32.lib") // link GLU32.lib

#define WINDOW_TITLE "Practical 7 texture"

//Step1 : variable declaration
GLuint texture = 0;
BITMAP BMP;
HBITMAP hBMP = NULL;

// DEBUG: print to Visual Studio's Output window (View > Output, "Show output from: Debug")
void debugLog(const char* format, ...)
{
	char text[1024];
	va_list args;
	va_start(args, format);
	vsprintf_s(text, format, args);
	va_end(args);
	OutputDebugStringA("[DEBUG] ");
	OutputDebugStringA(text);
	OutputDebugStringA("\n");
}

LRESULT WINAPI WindowProcedure(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_DESTROY:
		PostQuitMessage(0);
		break;

	case WM_KEYDOWN:
		if (wParam == VK_ESCAPE) PostQuitMessage(0);

		break;

	default:
		break;
	}

	return DefWindowProc(hWnd, msg, wParam, lParam);
}
//-------------------------------------------------------------------- Reusable code
//Describe the frame buffer
bool initPixelFormat(HDC hdc)
{
	PIXELFORMATDESCRIPTOR pfd;
	ZeroMemory(&pfd, sizeof(PIXELFORMATDESCRIPTOR));

	//32-bit RGB-A colour
	pfd.cAlphaBits = 8;
	pfd.cColorBits = 32;

	//Depth
	pfd.cDepthBits = 24;

	pfd.cStencilBits = 0;

	//Double buffer
	pfd.dwFlags = PFD_DOUBLEBUFFER | PFD_SUPPORT_OPENGL | PFD_DRAW_TO_WINDOW;

	pfd.iLayerType = PFD_MAIN_PLANE;
	pfd.iPixelType = PFD_TYPE_RGBA;
	pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
	pfd.nVersion = 1;

	// choose pixel format returns the number most similar pixel format available
	// Find the closest match, and get the pixel format
	int n = ChoosePixelFormat(hdc, &pfd);

	// set pixel format returns whether it sucessfully set the pixel format
	if (SetPixelFormat(hdc, n, &pfd))
	{
		return true;
	}
	else
	{
		return false;
	}
}

//--------------------------------------------------------------------
void display() //Runs every frame according to the CPU
{

	glClearColor(0.15f, 0.15f, 0.18f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // FIX: depth test is on, so clear depth too

	glEnable(GL_TEXTURE_2D); // Step 4 a)
	glBindTexture(GL_TEXTURE_2D, texture);
	glColor3f(1.0f, 1.0f, 1.0f); // white: the texture is multiplied by this colour

	// Step 4 f): a texture coordinate BEFORE each vertex
	// (0,0) is the bottom-left corner of the picture, (1,1) the top-right corner
	glBegin(GL_QUADS);
	glTexCoord2f(0.0f, 0.0f); glVertex2f(-0.7f, -0.7f); // bottom left
	glTexCoord2f(1.0f, 0.0f); glVertex2f(0.7f, -0.7f); // bottom right
	glTexCoord2f(1.0f, 1.0f); glVertex2f(0.7f, 0.7f); // top right
	glTexCoord2f(0.0f, 1.0f); glVertex2f(-0.7f, 0.7f); // top left
	glEnd();

	glDisable(GL_TEXTURE_2D);
}

//--------------------------------------------------------------------
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow)
{
	WNDCLASSEX wc;
	ZeroMemory(&wc, sizeof(WNDCLASSEX));

	wc.cbSize = sizeof(WNDCLASSEX);
	wc.hInstance = GetModuleHandle(NULL);
	wc.lpfnWndProc = WindowProcedure;
	wc.lpszClassName = WINDOW_TITLE;
	wc.style = CS_HREDRAW | CS_VREDRAW;

	if (!RegisterClassEx(&wc)) { debugLog("RegisterClassEx FAILED, error %lu", GetLastError()); return false; }
	RECT rc = { 0,0,640,640 };
	HWND hWnd = CreateWindow(WINDOW_TITLE, WINDOW_TITLE, WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
		NULL, NULL, wc.hInstance, NULL);

	//--------------------------------
	//	Initialize window for OpenGL
	//--------------------------------

	HDC hdc = GetDC(hWnd);

	//	initialize pixel format for the window
	if (!initPixelFormat(hdc)) debugLog("SetPixelFormat FAILED, error %lu", GetLastError());

	//	get an openGL context
	HGLRC hglrc = wglCreateContext(hdc);

	//	make context current
	if (!wglMakeCurrent(hdc, hglrc)) { debugLog("wglMakeCurrent FAILED, error %lu", GetLastError()); return false; }
	debugLog("OpenGL OK: %s / %s", (const char*)glGetString(GL_VENDOR), (const char*)glGetString(GL_RENDERER));


	// ---------------------------------------------------
	// End initialization
	// ---------------------------------------------------

	// Step 3: initialize texture info (ONCE, after the OpenGL context exists)
	glPixelStorei(GL_UNPACK_ALIGNMENT, 4); // a) each BMP row is padded to a multiple of 4 bytes
	hBMP = (HBITMAP)LoadImageA(GetModuleHandle(NULL), "Box.bmp", IMAGE_BITMAP,
		0, 0, LR_CREATEDIBSECTION | LR_LOADFROMFILE); // b) read the file

	char workDir[MAX_PATH] = "";
	GetCurrentDirectoryA(MAX_PATH, workDir);
	debugLog("Working folder: %s", workDir);
	debugLog("Looking for:    %s\\Box.bmp", workDir);

	if (hBMP == NULL)
	{
		debugLog("LoadImage FAILED, error %lu (2 = file not in that folder)", GetLastError());
		MessageBoxA(hWnd, "Box.bmp was not found. Put it in the project folder.", "Practical 7", MB_OK);
		return false;
	}

	GetObject(hBMP, sizeof(BMP), &BMP); // c) width, height and pixels into BMP
	debugLog("Box.bmp loaded: %ld x %ld, %d bits per pixel (must be 24)", BMP.bmWidth, BMP.bmHeight, BMP.bmBitsPixel);
	if (BMP.bmBitsPixel != 24)
		MessageBoxA(hWnd, "Box.bmp is not 24-bit. Open it in Paint > Save As > 24-bit Bitmap.", "Practical 7", MB_OK);

	// Step 4: assign texture (b to e here, ONCE; a and f are in display)
	glGenTextures(1, &texture);                                       // b) get an unused texture
	glBindTexture(GL_TEXTURE_2D, texture);                            // c) create the texture
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); // d) filters
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, BMP.bmWidth, BMP.bmHeight, 0, GL_BGR_EXT, GL_UNSIGNED_BYTE, BMP.bmBits);

	debugLog("glTexImage2D -> glGetError = 0x%X (0 = OK)", glGetError());

	DeleteObject(hBMP);


	// The projection
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glOrtho(-1.0, 1.0, -1.0, 1.0, -1.0, 1.0);
	glMatrixMode(GL_MODELVIEW);

	glEnable(GL_DEPTH_TEST);

	ShowWindow(hWnd, nCmdShow);

	MSG msg;
	ZeroMemory(&msg, sizeof(msg));

	while (true)
	{
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
		{
			if (msg.message == WM_QUIT) break;

			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

		display();

		SwapBuffers(hdc);
	}

	debugLog("Program closed normally");

	glDeleteTextures(1, &texture);
	wglMakeCurrent(NULL, NULL);
	wglDeleteContext(hglrc);
	ReleaseDC(hWnd, hdc);

	UnregisterClass(WINDOW_TITLE, wc.hInstance);

	return true;
}
//--------------------------------------------------------------------