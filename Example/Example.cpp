#include <Windows.h>
#include <string>
#include <thread>
#include <vector>
#include <d3d9.h>
#include "Console/ConsolePrint.h"
#include "DMAHC/DMARunner.h"
#include "OffFunctions.h"
#pragma comment(lib,"d3d9.lib")
#pragma comment(lib, "D3dx9")
IDirect3DTexture9* masterlogo;
#include "ImGui/imgui.h"
#include "ImGui/imgui_impl_dx9.h"
#include "ImGui/imgui_impl_win32.h"
#include <Example/Scanner/Dumper.h>

HWND main_hwnd = nullptr;
LPDIRECT3DDEVICE9        g_pd3dDevice;
D3DPRESENT_PARAMETERS    g_d3dpp;
LPDIRECT3D9              g_pD3D;
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
bool d3dact = true;
uintptr_t FindSharedDataVA();   // function prototype
extern Memory mem;


bool CreateDeviceD3D(HWND hWnd)
{
	if ((g_pD3D = Direct3DCreate9(D3D_SDK_VERSION)) == NULL)
		return false;

	// Create the D3DDevice
	ZeroMemory(&g_d3dpp, sizeof(g_d3dpp));
	g_d3dpp.Windowed = TRUE;
	g_d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
	g_d3dpp.BackBufferFormat = D3DFMT_UNKNOWN;
	g_d3dpp.EnableAutoDepthStencil = TRUE;
	g_d3dpp.AutoDepthStencilFormat = D3DFMT_D16;
	g_d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;           // Present with vsync
	//g_d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;   // Present without vsync, maximum unthrottled framerate
	if (g_pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd, D3DCREATE_HARDWARE_VERTEXPROCESSING, &g_d3dpp, &g_pd3dDevice) < 0)
		return false;
	return true;
}

void CleanupDeviceD3D()
{
	if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = NULL; }
	if (g_pD3D) { g_pD3D->Release(); g_pD3D = NULL; }
}

void ResetDevice()
{
	ImGui_ImplDX9_InvalidateDeviceObjects();
	HRESULT hr = g_pd3dDevice->Reset(&g_d3dpp);
	if (hr == D3DERR_INVALIDCALL)
		IM_ASSERT(0);
	ImGui_ImplDX9_CreateDeviceObjects();
}

int APIENTRY LoginWin(HINSTANCE, HINSTANCE, LPSTR, int)
{
#pragma region D3DX9/IMGUI SETUP
	do {
		WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(NULL), NULL, NULL, NULL, NULL,L"DMA Example", NULL};
		RegisterClassEx(&wc);
		main_hwnd = CreateWindow(wc.lpszClassName, L"DMA Example", WS_POPUP, 0, 0, 5, 5, NULL, NULL, wc.hInstance, NULL);

		if (!CreateDeviceD3D(main_hwnd)) {
			CleanupDeviceD3D();
			UnregisterClass(wc.lpszClassName, wc.hInstance);
			return 1;
		}
		ShowWindow(main_hwnd, SW_HIDE);
		UpdateWindow(main_hwnd);

		HWND Stealth;
		AllocConsole();
		Stealth = FindWindowA("ConsoleWindowClass", NULL);
		ShowWindow(Stealth, 0);

		ImGui::CreateContext();
		ImGuiIO& io = ImGui::GetIO();
		io.IniFilename = nullptr;
		io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

		constexpr auto ColorFromBytes = [](uint8_t r, uint8_t g, uint8_t b)
		{
			return ImVec4((float)r / 255.0f, (float)g / 255.0f, (float)b / 255.0f, 1.0f);
		};

		auto& style = ImGui::GetStyle();
		ImVec4* colors = style.Colors;

		const ImVec4 bgColor = ColorFromBytes(37, 37, 38);
		const ImVec4 lightBgColor = ColorFromBytes(82, 82, 85);
		const ImVec4 veryLightBgColor = ColorFromBytes(90, 90, 95);

		const ImVec4 panelColor = ColorFromBytes(51, 51, 55);
		const ImVec4 panelHoverColor = ColorFromBytes(29, 151, 236);
		const ImVec4 panelActiveColor = ColorFromBytes(0, 224, 255);

		const ImVec4 textColor = ColorFromBytes(255, 255, 255);
		const ImVec4 textDisabledColor = ColorFromBytes(151, 151, 151);
		const ImVec4 borderColor = ColorFromBytes(78, 78, 78);

		colors[ImGuiCol_Text] = textColor;
		colors[ImGuiCol_TextDisabled] = textDisabledColor;
		colors[ImGuiCol_TextSelectedBg] = panelActiveColor;
		colors[ImGuiCol_WindowBg] = bgColor;
		colors[ImGuiCol_ChildBg] = ColorFromBytes(121, 121, 121);;
		colors[ImGuiCol_PopupBg] = bgColor;
		colors[ImGuiCol_Border] = borderColor;
		colors[ImGuiCol_BorderShadow] = borderColor;
		colors[ImGuiCol_FrameBg] = panelColor;
		colors[ImGuiCol_FrameBgHovered] = panelHoverColor;
		colors[ImGuiCol_FrameBgActive] = panelActiveColor;
		colors[ImGuiCol_TitleBg] = bgColor;
		colors[ImGuiCol_TitleBgActive] = bgColor;
		colors[ImGuiCol_TitleBgCollapsed] = bgColor;
		colors[ImGuiCol_MenuBarBg] = panelColor;
		colors[ImGuiCol_ScrollbarBg] = panelColor;
		colors[ImGuiCol_ScrollbarGrab] = lightBgColor;
		colors[ImGuiCol_ScrollbarGrabHovered] = veryLightBgColor;
		colors[ImGuiCol_ScrollbarGrabActive] = veryLightBgColor;
		colors[ImGuiCol_CheckMark] = panelActiveColor;
		colors[ImGuiCol_SliderGrab] = panelHoverColor;
		colors[ImGuiCol_SliderGrabActive] = panelActiveColor;
		colors[ImGuiCol_Button] = panelColor;
		colors[ImGuiCol_ButtonHovered] = panelHoverColor;
		colors[ImGuiCol_ButtonActive] = panelHoverColor;
		colors[ImGuiCol_Header] = panelColor;
		colors[ImGuiCol_HeaderHovered] = panelHoverColor;
		colors[ImGuiCol_HeaderActive] = panelActiveColor;
		colors[ImGuiCol_Separator] = borderColor;
		colors[ImGuiCol_SeparatorHovered] = borderColor;
		colors[ImGuiCol_SeparatorActive] = borderColor;
		colors[ImGuiCol_ResizeGrip] = bgColor;
		colors[ImGuiCol_ResizeGripHovered] = panelColor;
		colors[ImGuiCol_ResizeGripActive] = lightBgColor;
		colors[ImGuiCol_PlotLines] = panelActiveColor;
		colors[ImGuiCol_PlotLinesHovered] = panelHoverColor;
		colors[ImGuiCol_PlotHistogram] = panelActiveColor;
		colors[ImGuiCol_PlotHistogramHovered] = panelHoverColor;
		colors[ImGuiCol_DragDropTarget] = bgColor;
		colors[ImGuiCol_NavHighlight] = bgColor;
		colors[ImGuiCol_DockingPreview] = panelActiveColor;
		colors[ImGuiCol_Tab] = bgColor;
		colors[ImGuiCol_TabActive] = panelActiveColor;
		colors[ImGuiCol_TabUnfocused] = bgColor;
		colors[ImGuiCol_TabUnfocusedActive] = panelActiveColor;
		colors[ImGuiCol_TabHovered] = panelHoverColor;

		style.WindowRounding = 0.0f;
		style.ChildRounding = 0.0f;
		style.FrameRounding = 0.0f;
		style.GrabRounding = 0.0f;
		style.PopupRounding = 0.0f;
		style.ScrollbarRounding = 0.0f;
		style.TabRounding = 0.0f;

		ImGui_ImplWin32_Init(main_hwnd);
		ImGui_ImplDX9_Init(g_pd3dDevice);

		MSG msg;
		ZeroMemory(&msg, sizeof(msg));

		while (msg.message != WM_QUIT && d3dact)
		{
			if (PeekMessage(&msg, NULL, 0U, 0U, PM_REMOVE))
			{
				TranslateMessage(&msg);
				DispatchMessage(&msg);
				continue;
			}

#pragma endregion

			ImGui_ImplDX9_NewFrame();
			ImGui_ImplWin32_NewFrame();
			ImGui::NewFrame();
			{
				DWORD window_flags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse;
				RECT screen_rect;
				GetWindowRect(GetDesktopWindow(), &screen_rect);
				auto x = float(screen_rect.right - 800) / 2.f;
				auto y = float(screen_rect.bottom - 400) / 2.f;
				ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Once);
				ImGui::SetNextWindowSize(ImVec2(800, 400));
				ImGui::SetNextWindowBgAlpha(1.0f);
				//
				static bool autoScroll = true;
				static int filterLevel = 0; // -1 = show all
				

				ImGui::Begin("DMA Console");
				/// <summary>
				

				if (ImGui::Button("Select Process"))
				{
					InitDMALibs();
					ImGui::OpenPopup("ProcessSelectorPopup");
				}

				if (ImGui::BeginPopupModal("ProcessSelectorPopup", NULL, ImGuiWindowFlags_AlwaysAutoResize))
				{
					ImGui::Text("Select a process to attach DMA:");
					ImGui::Separator();

					static char searchBuf[128] = "";
					ImGui::InputText("Search", searchBuf, sizeof(searchBuf));

					auto processes = mem.GetProcessList();

					ImGui::BeginChild("ProcessListChild", ImVec2(350, 400), true);

					for (auto& [name, pid] : processes)
					{
						// ⭐ FILTER: skip invalid or service/system processes
						if (pid <= 0 || name.empty())
							continue;

						std::string lower = name;
						std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

						if (lower.find("svchost") != std::string::npos) continue;
						if (lower.find("service") != std::string::npos) continue;
						if (lower.find("system") != std::string::npos) continue;
						if (lower.find("idle") != std::string::npos) continue;
						if (lower.find("winlogon") != std::string::npos) continue;
						if (lower.find("csrss") != std::string::npos) continue;
						if (lower.find("smss") != std::string::npos) continue;
						if (lower.find("msedge") != std::string::npos) continue;

						// ⭐ SEARCH FILTER
						if (searchBuf[0] != '\0')
						{
							std::string searchLower = searchBuf;
							std::transform(searchLower.begin(), searchLower.end(), searchLower.begin(), ::tolower);

							if (lower.find(searchLower) == std::string::npos)
								continue;
						}

						std::string label = name + " (PID " + std::to_string(pid) + ")";

						if (ImGui::Selectable(label.c_str()))
						{
							processNameInput = Trim(name);
							selectedProcessName = Trim(name.c_str());
							selectedPID = pid;

							ConsolePrint("[DMA] Selected process: (" + name + ")");

							ImGui::CloseCurrentPopup();
						}
					}

					ImGui::EndChild();

					if (ImGui::Button("Close"))
						ImGui::CloseCurrentPopup();

					ImGui::EndPopup();
				}
				if (ImGui::Button("Initialize DMA/Start"))
					StartDMA(selectedProcessName);
				
				ImGui::Separator();

				// Tabs
				if (ImGui::BeginTabBar("ConsoleTabs"))
				{
					if (ImGui::BeginTabItem("Console"))
					{
						// Filters
						ImGui::Text("Filters:");
						ImGui::SameLine();
						if (ImGui::Button("All")) filterLevel = -1;
						ImGui::SameLine();
						if (ImGui::Button("Info")) filterLevel = 0;
						ImGui::SameLine();
						if (ImGui::Button("Success")) filterLevel = 1;
						ImGui::SameLine();
						if (ImGui::Button("Warn")) filterLevel = 2;
						ImGui::SameLine();
						if (ImGui::Button("Error")) filterLevel = 3;
						ImGui::SameLine();
						if (ImGui::Button("Read Error")) filterLevel = 4;
						ImGui::SameLine();
						if (ImGui::Button("Lag Spike Warnings")) filterLevel = 5;

						ImGui::Checkbox("Auto Scroll", &autoScroll);

						ImGui::BeginChild("ScrollRegion", ImVec2(0, -30), true);

						{
							std::lock_guard<std::mutex> lock(g_ConsoleMutex);
							for (auto& line : g_ConsoleLines)
							{
								if (filterLevel != -1 && line.level != filterLevel)
									continue;

								// Purple timestamp
								ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.3f, 1.0f, 1.0f));
								ImGui::TextUnformatted(line.timestamp.c_str());
								ImGui::PopStyleColor();

								ImGui::SameLine();

								// Colored message
								ImGui::PushStyleColor(ImGuiCol_Text, line.color);
								ImGui::TextUnformatted(line.text.c_str());
								ImGui::PopStyleColor();
							}
						}

						if (autoScroll)
							ImGui::SetScrollHereY(1.0f);

						ImGui::EndChild();

						if (ImGui::Button("Clear Console"))
						{
							std::lock_guard<std::mutex> lock(g_ConsoleMutex);
							g_ConsoleLines.clear();
						}
						ImGui::SameLine();
						if (ImGui::Button("Exit"))
							exit(0);

						ImGui::EndTabItem();
					}
					if (ImGui::BeginTabItem("Toolkit"))
					{
						if (ImGui::BeginTabBar("ToolkitTabs"))
						{
							if (ImGui::BeginTabItem("Dumper"))
							{
								if (ImGui::Button("Run Offset Scan"))
								{
									RunDumperScan();
									ImGui::OpenPopup("DumperPopup");
								}

								if (ImGui::BeginPopup("DumperPopup"))
								{
									if (ImGui::BeginTabBar("DumperTabs"))
									{
										if (ImGui::BeginTabItem("Player"))
										{
											ImGui::TextUnformatted(GetPlayerDump().c_str());
											ImGui::EndTabItem();
										}

										if (ImGui::BeginTabItem("Bones"))
										{
											ImGui::TextUnformatted(GetBoneDump().c_str());
											ImGui::EndTabItem();
										}

										if (ImGui::BeginTabItem("Camera"))
										{
											ImGui::TextUnformatted(GetCameraDump().c_str());
											ImGui::EndTabItem();
										}

										if (ImGui::BeginTabItem("Weapons"))
										{
											ImGui::TextUnformatted(GetWeaponDump().c_str());
											ImGui::EndTabItem();
										}

										ImGui::EndTabBar();
									}

									ImGui::EndPopup();
								}

								ImGui::EndTabItem(); // END Dumper
							}

							ImGui::EndTabBar(); // END ToolkitTabs
						}

						ImGui::EndTabItem(); // END Toolkit
					}
					if (ImGui::BeginTabItem("DMA"))
					{
						if (ImGui::BeginTabBar("DMASubTabs"))
						{
							// ============================================================
							//  PERFORMANCE METRICS TAB (FULL VERSION)
							// ============================================================
							if (ImGui::BeginTabItem("Performance"))
							{
								static bool autoPerf = true;
								ImGui::Checkbox("Auto Refresh", &autoPerf);

								static float readLatencyUS = 0.f;
								static float readSpeedBps = 0.f;

								static float latencyHistory[100] = { 0 };
								static int latencyIndex = 0;

								if (autoPerf)
								{
									char buffer[256];

									auto start = std::chrono::high_resolution_clock::now();
									mem.Read(mem.GetBaseAddress(), buffer, sizeof(buffer));
									auto end = std::chrono::high_resolution_clock::now();

									readLatencyUS = std::chrono::duration<float, std::micro>(end - start).count();
									readSpeedBps = sizeof(buffer) / (readLatencyUS / 1'000'000.f);

									latencyHistory[latencyIndex] = readLatencyUS;
									latencyIndex = (latencyIndex + 1) % 100;
								}

								ImGui::Separator();
								ImGui::Text("Latency: %.2f microseconds", readLatencyUS);
								ImGui::Text("Read Speed: %.2f bytes/sec", readSpeedBps);

								ImGui::Separator();
								ImGui::PlotLines("Latency History (µs)", latencyHistory, 100);

								ImGui::EndTabItem();
							}


							// ============================
							// MODULE VIEWER TAB
							// ============================
							if (ImGui::BeginTabItem("Modules"))
							{
								ImGui::Text("Loaded Modules");

								auto modules = mem.GetModuleList(mem.GetProcessName());

								ImGui::BeginChild("ModuleList", ImVec2(0, -30), true);

								for (auto& mod : modules)
								{
									uintptr_t base = mem.GetBaseDaddy(mod.c_str());

									ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "%s", mod.c_str());
									ImGui::BulletText("Base: 0x%llX", base);
									ImGui::Separator();
								}


								ImGui::EndChild();
								ImGui::EndTabItem();
							}

							// ============================
							// SIGNATURE SCANNER TAB
							// ============================
							if (ImGui::BeginTabItem("Sig Scanner"))
							{
								static char sigInput[256] = "";
								static uintptr_t sigResult = 0;

								ImGui::InputText("Signature", sigInput, sizeof(sigInput));

								if (ImGui::Button("Scan"))
								{
									uintptr_t start = mem.GetBaseAddress();
									uintptr_t end = start + mem.GetBaseSize();
									sigResult = mem.FindSignature(sigInput, start, end);
								}

								if (sigResult)
								{
									ImGui::Separator();
									ImGui::TextColored(ImVec4(1.0f, 0.4f, 1.0f, 1.0f),
										"Found signature at: 0x%llX", sigResult);

									unsigned char dump[64];
									mem.Read(sigResult, dump, sizeof(dump));

									ImGui::Separator();
									ImGui::Text("Hex Dump:");

									ImGui::BeginChild("HexDump", ImVec2(0, 200), true);

									for (int i = 0; i < 64; i += 16)
									{
										char line[128];
										sprintf_s(line, "%08llX: ", sigResult + i);

										for (int j = 0; j < 16; j++)
											sprintf_s(line + strlen(line), 4, "%02X ", dump[i + j]);

										ImGui::TextUnformatted(line);
									}

									ImGui::EndChild();
								}

								ImGui::EndTabItem();
							}
							if (ImGui::BeginTabItem("Memory Viewer"))
							{
								static uintptr_t viewAddr = mem.GetBaseAddress();
								static unsigned char buffer[256];

								ImGui::InputScalar("Address", ImGuiDataType_U64, &viewAddr);

								if (ImGui::Button("Read"))
									mem.Read(viewAddr, buffer, sizeof(buffer));

								ImGui::Separator();
								ImGui::BeginChild("HexView", ImVec2(0, 300), true);

								for (int i = 0; i < 256; i += 16)
								{
									char line[128];
									sprintf_s(line, "%08llX: ", viewAddr + i);

									for (int j = 0; j < 16; j++)
										sprintf_s(line + strlen(line), 4, "%02X ", buffer[i + j]);

									ImGui::TextUnformatted(line);
								}

								ImGui::EndChild();
								ImGui::EndTabItem();
							}
							// ============================================================
							//  LIVE CR3 MONITOR TAB (SAFE VERSION)
							// ============================================================
							if (ImGui::BeginTabItem("CR3 Monitor"))
							{
								static bool autoCR3 = true;
								ImGui::Checkbox("Auto Refresh", &autoCR3);

								static bool cr3Fixed = false;

								if (autoCR3)
									cr3Fixed = mem.FixCr3();   // we know this exists

								ImGui::Separator();

								ImGui::TextColored(
									cr3Fixed ? ImVec4(0.2f, 1.0f, 0.2f, 1.0f) : ImVec4(1.0f, 0.2f, 0.2f, 1.0f),
									"CR3 Fixed: %s",
									cr3Fixed ? "Yes" : "No"
								);

								if (ImGui::Button("Force Fix CR3"))
								{
									bool ok = mem.FixCr3();
									ConsoleInfo(ok ? "[CR3] Fix successful." : "[CR3] Fix failed.");
									cr3Fixed = ok;
								}

								ImGui::EndTabItem();
							}



							ImGui::EndTabBar();
						}

						ImGui::EndTabItem();
					}



					ImGui::EndTabBar();
				}

				ImGui::End();
			}
			ImGui::EndFrame();
			////////////////////////
			g_pd3dDevice->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
			if (g_pd3dDevice->BeginScene() >= 0)
			{
				ImGui::Render();
				ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
				g_pd3dDevice->EndScene();
			}
			if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
			{
				ImGui::UpdatePlatformWindows();
				ImGui::RenderPlatformWindowsDefault();
			}
			HRESULT result = g_pd3dDevice->Present(NULL, NULL, NULL, NULL);
			if (result == D3DERR_DEVICELOST && g_pd3dDevice->TestCooperativeLevel() == D3DERR_DEVICENOTRESET) {
				ResetDevice();
			}
			if (!d3dact) {
				msg.message = WM_QUIT;
			}
		}

		ImGui_ImplDX9_Shutdown();
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();
		CleanupDeviceD3D();
		//DestroyWindow(main_hwnd);
		UnregisterClass(wc.lpszClassName, wc.hInstance);
		//	return 0;
	} while (true);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
		return true;
	switch (msg)
	{
	case WM_SIZE:
		if (g_pd3dDevice != NULL && wParam != SIZE_MINIMIZED)
		{
			g_d3dpp.BackBufferWidth = LOWORD(lParam);
			g_d3dpp.BackBufferHeight = HIWORD(lParam);
			ResetDevice();
		}
		return 0;
	case WM_SYSCOMMAND:
		if ((wParam & 0xfff0) == SC_KEYMENU)
			return 0;
		break;
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProc(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow)
{
	LoginWin(0, 0, 0, 0);
}
