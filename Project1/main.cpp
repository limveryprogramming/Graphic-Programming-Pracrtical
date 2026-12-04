#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <stdio.h>

#pragma comment (lib, "OpenGL32.lib") //Get the OpenGL library
#pragma comment (lib, "GLU32.lib") // link GLU32.lib

#define WINDOW_TITLE "P8 Shadow - Left/Right: light 1, A/D: light 2, SPACE: shadow on/off"

GLUquadricObj* var = NULL;

// Step 2: light source above the sphere (x and z start at 0)
float lightX = 0.0f, lightY = 8.0f, lightZ = 0.0f;

// Q2: second light source
float light2X = 4.0f, light2Y = 9.0f, light2Z = 2.0f;

bool showShadow = true;
const float lightSpeed = 0.2f;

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

		// Q1: move light 1 along x with Left / Right
		else if (wParam == VK_LEFT)  lightX -= lightSpeed;
		else if (wParam == VK_RIGHT) lightX += lightSpeed;

		// Q2 (c): another pair of keys to move light 2
		else if (wParam == 'A') light2X -= lightSpeed;
		else if (wParam == 'D') light2X += lightSpeed;

		else if (wParam == VK_SPACE) showShadow = !showShadow;

		debugLog("light1 x = %.2f, light2 x = %.2f, shadow %s",
			lightX, light2X, showShadow ? "ON" : "OFF");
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

//-------------------------------------------------------------------- Objects

// The plane at y = 0
void drawPlane()
{
	glColor3f(0.5f, 0.5f, 0.5f);
	glBegin(GL_QUADS);
	glNormal3f(0.0f, 1.0f, 0.0f);
	glVertex3f(-8.0f, 0.0f, -8.0f);
	glVertex3f(-8.0f, 0.0f, 8.0f);
	glVertex3f(8.0f, 0.0f, 8.0f);
	glVertex3f(8.0f, 0.0f, -8.0f);
	glEnd();
}

// Object 1: the sphere
void drawSphere()
{
	gluSphere(var, 1.0, 30, 30);
}

// Q3: object 2, a cube (size 1.6) with normals so it is lit properly
void drawCube()
{
	float s = 0.8f;
	glBegin(GL_QUADS);
	// front
	glNormal3f(0, 0, 1);
	glVertex3f(-s, -s, s); glVertex3f(s, -s, s); glVertex3f(s, s, s); glVertex3f(-s, s, s);
	// back
	glNormal3f(0, 0, -1);
	glVertex3f(s, -s, -s); glVertex3f(-s, -s, -s); glVertex3f(-s, s, -s); glVertex3f(s, s, -s);
	// left
	glNormal3f(-1, 0, 0);
	glVertex3f(-s, -s, -s); glVertex3f(-s, -s, s); glVertex3f(-s, s, s); glVertex3f(-s, s, -s);
	// right
	glNormal3f(1, 0, 0);
	glVertex3f(s, -s, s); glVertex3f(s, -s, -s); glVertex3f(s, s, -s); glVertex3f(s, s, s);
	// top
	glNormal3f(0, 1, 0);
	glVertex3f(-s, s, s); glVertex3f(s, s, s); glVertex3f(s, s, -s); glVertex3f(-s, s, -s);
	// bottom
	glNormal3f(0, -1, 0);
	glVertex3f(-s, -s, -s); glVertex3f(s, -s, -s); glVertex3f(s, -s, s); glVertex3f(-s, -s, s);
	glEnd();
}

// Where each object sits in the scene (used for the object AND its shadow)
void placeSphere() { glTranslatef(0.0f, 3.0f, 0.0f); }                                     // Step 1
void placeCube()   { glTranslatef(-3.0f, 2.0f, 1.5f); glRotatef(30.0f, 0.0f, 1.0f, 0.0f); } // Q3

// Small yellow ball to show where a light is
void drawLightMarker(float x, float y, float z)
{
	glPushMatrix();
	glTranslatef(x, y, z);
	glColor3f(1.0f, 1.0f, 0.0f);
	gluSphere(var, 0.15, 10, 10);
	glPopMatrix();
}

//-------------------------------------------------------------------- Shadow

// Step 3 b): squish matrix from the light position (lx, ly, lz), flattens onto y = 0
//   | ly  -lx  0   0  |       m0 m4 m8  m12
//   | 0    0   0   0  |       m1 m5 m9  m13
//   | 0   -lz  ly  0  |       m2 m6 m10 m14
//   | 0   -1   0   ly |       m3 m7 m11 m15
void setSquishMatrix(GLfloat matrix[16], float lx, float ly, float lz)
{
	matrix[0] = ly;   matrix[4] = -lx;  matrix[8] = 0.0f;  matrix[12] = 0.0f;
	matrix[1] = 0.0f; matrix[5] = 0.0f; matrix[9] = 0.0f;  matrix[13] = 0.0f;
	matrix[2] = 0.0f; matrix[6] = -lz;  matrix[10] = ly;   matrix[14] = 0.0f;
	matrix[3] = 0.0f; matrix[7] = -1.0f; matrix[11] = 0.0f; matrix[15] = ly;
}

// Draw the shadows of every object, cast by one light
void drawShadows(float lx, float ly, float lz, float height)
{
	GLfloat matrix[16];
	setSquishMatrix(matrix, lx, ly, lz);

	// sphere shadow
	glPushMatrix();
	glTranslatef(0.0f, height, 0.0f); // a) slightly above the plane (avoid z-fighting)
	glMultMatrixf(matrix);            // c) squish onto the plane
	placeSphere();                    // d) same position as the sphere
	drawSphere();                     // e) draw the sphere as the shadow
	glPopMatrix();

	// Q3: cube shadow, same method
	glPushMatrix();
	glTranslatef(0.0f, height, 0.0f);
	glMultMatrixf(matrix);
	placeCube();
	drawCube();
	glPopMatrix();
}

//--------------------------------------------------------------------
void display() //Runs every frame according to the CPU
{
	glClearColor(0.2f, 0.2f, 0.6f, 1.0f); // blue background like the sheet
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	gluLookAt(0.0, 9.0, 15.0,   // eye
		0.0, 1.5, 0.0,          // look at
		0.0, 1.0, 0.0);         // up

	// Lights are positioned in world space (after the camera)
	GLfloat light1Pos[] = { lightX, lightY, lightZ, 1.0f };
	GLfloat light2Pos[] = { light2X, light2Y, light2Z, 1.0f };
	glLightfv(GL_LIGHT0, GL_POSITION, light1Pos);
	glLightfv(GL_LIGHT1, GL_POSITION, light2Pos);

	// ---- unlit things: plane, shadows, light markers
	glDisable(GL_LIGHTING);

	drawPlane();

	if (showShadow)
	{
		glColor3f(0.2f, 0.2f, 0.2f);               // dark shadow colour
		drawShadows(lightX, lightY, lightZ, 0.01f);    // shadow from light 1
		glColor3f(0.3f, 0.3f, 0.3f);
		drawShadows(light2X, light2Y, light2Z, 0.02f); // Q2: shadow from light 2
	}

	drawLightMarker(lightX, lightY, lightZ);
	drawLightMarker(light2X, light2Y, light2Z);

	// ---- lit objects
	glEnable(GL_LIGHTING);

	glPushMatrix();
	placeSphere();
	glColor3f(0.1f, 0.1f, 0.1f); // dark shiny ball like the sheet
	drawSphere();
	glPopMatrix();

	glPushMatrix();
	placeCube();
	glColor3f(0.8f, 0.3f, 0.2f);
	drawCube();
	glPopMatrix();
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
	RECT rc = { 0,0,800,800 };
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

	var = gluNewQuadric();

	// The projection
	RECT client;
	GetClientRect(hWnd, &client);
	int w = client.right - client.left, h = client.bottom - client.top;
	if (h == 0) h = 1;
	glViewport(0, 0, w, h);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluPerspective(45.0, (double)w / h, 0.1, 100.0);
	glMatrixMode(GL_MODELVIEW);

	glEnable(GL_DEPTH_TEST);

	// Lighting setup
	glEnable(GL_NORMALIZE);
	glEnable(GL_COLOR_MATERIAL);
	glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
	GLfloat specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
	glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 60.0f);

	GLfloat ambient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
	GLfloat white[] = { 0.8f, 0.8f, 0.8f, 1.0f };
	GLfloat warm[] = { 0.6f, 0.5f, 0.4f, 1.0f };

	glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
	glLightfv(GL_LIGHT0, GL_DIFFUSE, white);
	glLightfv(GL_LIGHT0, GL_SPECULAR, white);
	glEnable(GL_LIGHT0);

	glLightfv(GL_LIGHT1, GL_DIFFUSE, warm); // Q2: second light
	glLightfv(GL_LIGHT1, GL_SPECULAR, warm);
	glEnable(GL_LIGHT1);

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

	gluDeleteQuadric(var);
	wglMakeCurrent(NULL, NULL);
	wglDeleteContext(hglrc);
	ReleaseDC(hWnd, hdc);

	UnregisterClass(WINDOW_TITLE, wc.hInstance);

	return true;
}
//--------------------------------------------------------------------
