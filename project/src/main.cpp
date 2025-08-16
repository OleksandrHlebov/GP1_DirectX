#include "pch.h"

#if defined(_DEBUG)
#include "vld.h"
#endif

#define COLOR_RESET   "\033[0m"
#define COLOR_RED     "\033[31m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_BLUE    "\033[34m"
#define COLOR_MAGENTA "\033[35m"
#define COLOR_CYAN    "\033[36m"
#define COLOR_WHITE   "\033[37m"

#undef main
#include "Renderer.h"

using namespace dae;

void PrintKeyBinds()
{
	std::wcout << COLOR_GREEN << "[Key Bindings - SHARED]\n" << COLOR_RESET;
	std::wcout << COLOR_YELLOW << "[F1] Toggle Rasterizer Mode (HARDWARE/SOFTWARE)\n" << COLOR_RESET;
	std::wcout << COLOR_YELLOW << "[F2] Toggle Vehicle Rotation (ON/OFF)\n" << COLOR_RESET;
	std::wcout << COLOR_YELLOW << "[F9] Cycle CullMode (BACK/FRONT/NONE)\n" << COLOR_RESET;
	std::wcout << COLOR_YELLOW << "[F10] Toggle Uniform ClearColor (ON/OFF)\n" << COLOR_RESET;
	std::wcout << COLOR_YELLOW << "[F11] Toggle Print FPS (ON/OFF)\n\n" << COLOR_RESET;
	std::wcout << COLOR_GREEN << "[Key Bindings - HARDWARE]\n" << COLOR_RESET;
	std::wcout << COLOR_CYAN << "[F3] Toggle FireFX (ON/OFF)\n" << COLOR_RESET;
	std::wcout << COLOR_CYAN << "[F4] Cycle Sampler State (POINT/LINEAR/ANISOTROPIC)\n" << COLOR_RESET;
	std::wcout << COLOR_WHITE << "EXTRA\n" << COLOR_RESET;
	std::wcout << COLOR_CYAN << "[0] Cycle Anisotropy Value (x1/x2/x4/x8/x16)\n" << COLOR_RESET;
	std::wcout << COLOR_CYAN << "[9] Toggle FXAA (ON/OFF)\n\n" << COLOR_RESET;
	std::wcout << COLOR_GREEN << "[Key Bindings - SOFTWARE]\n" << COLOR_RESET;
	std::wcout << COLOR_MAGENTA << "[F5] Cycle Shading Mode (COMBINED/OBSERVED_AREA/DIFFUSE/SPECULAR)\n" << COLOR_RESET;
	std::wcout << COLOR_MAGENTA << "[F6] Toggle NormalMap (ON/OFF)\n" << COLOR_RESET;
	std::wcout << COLOR_MAGENTA << "[F7] Toggle DepthBuffer Visualization (ON/OFF)\n" << COLOR_RESET;
	std::wcout << COLOR_MAGENTA << "[F8] Toggle BoundingBox Visualization (ON/OFF)\n\n" << COLOR_RESET;
	std::wcout << COLOR_RED << "[R] Reset Console\n\n" << COLOR_RESET;
}

void ShutDown(SDL_Window* pWindow)
{
	SDL_DestroyWindow(pWindow);
	SDL_Quit();
}

int main(int argc, char* args[])
{
	PrintKeyBinds();

	//Unreferenced parameters
	(void)argc;
	(void)args;

	//Create window + surfaces
	SDL_Init(SDL_INIT_VIDEO);

	const uint32_t width = 1920;
	const uint32_t height = 1080;

	SDL_Window* pWindow = SDL_CreateWindow(
		"DualRasterizer - Oleksandr Hlebov 2GD11",
		SDL_WINDOWPOS_UNDEFINED,
		SDL_WINDOWPOS_UNDEFINED,
		width, height, 0);

	if (!pWindow)
		return 1;

	//Initialize "framework"
	const auto pTimer = new Timer();
	const auto pRenderer = new Renderer(pWindow);
	bool renderSoftware{};
	bool printFPS{ true };


	//Start loop
	pTimer->Start();
	float printTimer = 0.f;
	bool isLooping = true;
	while (isLooping)
	{
		//--------- Get input events ---------
		SDL_Event e;
		while (SDL_PollEvent(&e))
		{
			switch (e.type)
			{
			case SDL_QUIT:
				isLooping = false;
				break;
			case SDL_KEYUP:
				if (e.key.keysym.scancode == SDL_SCANCODE_F1)
				{
					renderSoftware = !renderSoftware;
					std::wcout << "Rendering " << ((renderSoftware) ? "SOFTWARE\n" : "HARDWARE\n");
				}
				if (e.key.keysym.scancode == SDL_SCANCODE_F2)
					pRenderer->ToggleRotation();
				if (e.key.keysym.scancode == SDL_SCANCODE_F3)
					pRenderer->ToggleFireFX();
				if (e.key.keysym.scancode == SDL_SCANCODE_F4)
					pRenderer->SwitchFilterMode();
				if (e.key.keysym.scancode == SDL_SCANCODE_F5)
					pRenderer->CycleShadingMode();
				if (e.key.keysym.scancode == SDL_SCANCODE_F6)
					pRenderer->ToggleNormalMap();
				if (e.key.keysym.scancode == SDL_SCANCODE_F7)
					pRenderer->ToggleDepth();
				if (e.key.keysym.scancode == SDL_SCANCODE_F8)
					pRenderer->ToggleBoundingBoxes();
				if (e.key.keysym.scancode == SDL_SCANCODE_F9)
					pRenderer->CycleCullMode();
				if (e.key.keysym.scancode == SDL_SCANCODE_F10)
					pRenderer->ToggleUniformColor();
				if (e.key.keysym.scancode == SDL_SCANCODE_F11)
					printFPS = !printFPS;
				if (e.key.keysym.scancode == SDL_SCANCODE_0)
					pRenderer->SwitchAnisotropy();
				if (e.key.keysym.scancode == SDL_SCANCODE_9)
					pRenderer->ToggleFXAA();
				if (e.key.keysym.scancode == SDL_SCANCODE_R)
				{
					system("cls");
					PrintKeyBinds();
				}
				//Test for a key
				//if (e.key.keysym.scancode == SDL_SCANCODE_X)
				break;
			default: ;
			}
		}

		//--------- Update ---------
		pRenderer->Update(pTimer);

		//--------- Render ---------
		if (renderSoftware)
			pRenderer->RenderSoftware();
		else
			pRenderer->RenderHardware();

		//--------- Timer ---------
		pTimer->Update();
		printTimer += pTimer->GetElapsed();
		if (printTimer >= 1.f)
		{
			printTimer = 0.f;
			if (printFPS) std::cout << "dFPS: " << pTimer->GetdFPS() << std::endl;
		}
	}
	pTimer->Stop();

	//Shutdown "framework"
	delete pRenderer;
	delete pTimer;

	ShutDown(pWindow);
	return 0;
}