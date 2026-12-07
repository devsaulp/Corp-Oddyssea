
#include <fstream>  // Arregla el error de 'fout' sin definir


std::string TituloVynx = "MakuCorp";
std::string MemoryLogs = "Waiting Features...";
const char* cheat_name = "MakuCorp";

static int HideMenu, CloseMenu;
bool VyxnMain = false;
bool VyxnLogin = true;
bool Login_Verified = false;
bool inicio2 = false;
bool beepsound = true;
bool WaterMark = false;
static bool remembertxt = true;
HWND hdPlayerWindow;
std::string cfgRemember = "cmd";
std::string cfgRememberx = "cmd2";
int AimDistancia = 4000;
bool aimlag = false;
double getCurrentTime() {
	auto now = std::chrono::high_resolution_clock::now().time_since_epoch();
	return std::chrono::duration_cast<std::chrono::milliseconds>(now).count() / 4000.0;
}
// --- [ GLOBALES DE SISTEMA ] ---
HANDLE hCurrentUIThread = nullptr;
HMODULE hCurrentModule = nullptr;
HANDLE hCurrentBgThread = nullptr;
std::atomic<bool> running(true);

namespace var
{
    static float tab_alpha = 0.f; /* */ static float tab_add; /* */ static int active_tab = 0;

    bool interactive = false;
    float tab_right = 0, tab_left = 0;

    bool check[40], value[40];

    float col0[4] = { 1.0f, 0.0f, 0.0f, 1.0f };   
    float col1[4] = { 0.0f, 1.0f, 0.0f, 1.0f };   
    float col2[4] = { 0.0f, 0.0f, 1.0f, 1.0f };   
    float col3[4] = { 1.0f, 1.0f, 0.0f, 1.0f };   
    float col4[4] = { 1.0f, 0.0f, 1.0f, 1.0f };   
    float col5[4] = { 0.0f, 1.0f, 1.0f, 1.0f };   
    float col6[4] = { 1.0f, 0.5f, 0.0f, 1.0f };  
    float col7[4] = { 0.5f, 0.0f, 1.0f, 1.0f };  
    float col8[4] = { 0.0f, 0.5f, 1.0f, 1.0f };  
    float col9[4] = { 0.5f, 1.0f, 0.0f, 1.0f };  
    float col10[4] = { 1.0f, 0.0f, 0.5f, 1.0f }; 
    float col11[4] = { 0.0f, 1.0f, 0.5f, 1.0f }; 
    float col12[4] = { 0.5f, 0.0f, 1.0f, 1.0f }; 
    float col13[4] = { 0.0f, 0.5f, 1.0f, 1.0f }; 
    float col14[4] = { 1.0f, 0.5f, 0.5f, 1.0f }; 
    float col15[4] = { 0.5f, 1.0f, 0.5f, 1.0f }; 

    int slider_value[40], key[40], m[40], select[40];

    int selected[40];
    const char* items[4] = {"Selected", "Selected", "Selected", "Selected"};

    const char* pageNames[] = { "Selection", "LegitBot", "Visuals", "Esp Lines", "Misc", "Settings" };

    const ImVec2 buttonSize(125, 35);
    int page = 0;

    char search[120] = { "" };
    char Username[120] = { "" };
    char Password[120] = { "" };
    char Licence[120] = { "" };

	//Fake Lag
	bool fixlagv2;

}

namespace ImGui
{
	int rotation_start_index;
	void ImRotateStart()
	{
		rotation_start_index = ImGui::GetWindowDrawList()->VtxBuffer.Size;
	}

	ImVec2 ImRotationCenter()
	{
		ImVec2 l(FLT_MAX, FLT_MAX), u(-FLT_MAX, -FLT_MAX); // bounds

		const auto& buf = ImGui::GetWindowDrawList()->VtxBuffer;
		for (int i = rotation_start_index; i < buf.Size; i++)
			l = ImMin(l, buf[i].pos), u = ImMax(u, buf[i].pos);

		return ImVec2((l.x + u.x) / 2, (l.y + u.y) / 2); // or use _ClipRectStack?
	}


	void ImRotateEnd(float rad, ImVec2 center = ImRotationCenter())
	{
		float s = sin(rad), c = cos(rad);
		center = ImRotate(center, s, c) - center;

		auto& buf = ImGui::GetWindowDrawList()->VtxBuffer;
		for (int i = rotation_start_index; i < buf.Size; i++)
			buf[i].pos = ImRotate(buf[i].pos, s, c) - center;
	}
}

struct Notification {
	int id;
	std::string icon, message, information;
	std::chrono::steady_clock::time_point startTime;
	std::chrono::steady_clock::time_point endTime;
	ImU32 color;
};

class NotificationSystem {
public:
	NotificationSystem() : notificationIdCounter(0) {}

	void AddNotification(const std::string& icon, const std::string& information, const std::string& message, int durationMs, ImU32 color) {
		auto now = std::chrono::steady_clock::now();
		auto endTime = now + std::chrono::milliseconds(durationMs);
		notifications.push_back({ notificationIdCounter++, icon, information, message, now, endTime, color });
	}

	void DrawNotifications() {
		auto now = std::chrono::steady_clock::now();

		std::sort(notifications.begin(), notifications.end(),
			[now](const Notification& a, const Notification& b) -> bool {
				float durationA = std::chrono::duration_cast<std::chrono::milliseconds>(a.endTime - a.startTime).count();
				float elapsedA = std::chrono::duration_cast<std::chrono::milliseconds>(now - a.startTime).count();
				float percentageA = (durationA - elapsedA) / durationA;

				float durationB = std::chrono::duration_cast<std::chrono::milliseconds>(b.endTime - b.startTime).count();
				float elapsedB = std::chrono::duration_cast<std::chrono::milliseconds>(now - b.startTime).count();
				float percentageB = (durationB - elapsedB) / durationB;

				return percentageA < percentageB;
			}
		);

		int currentNotificationPosition = 0;

		for (auto& notification : notifications) {
			if (now < notification.endTime) {
				float duration = std::chrono::duration_cast<std::chrono::milliseconds>(notification.endTime - notification.startTime).count();
				float elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - notification.startTime).count();
				float percentage = (duration - elapsed) / duration * 100.0f;

				ShowNotification(currentNotificationPosition, notification.icon, notification.information, notification.message, percentage, notification.color);
				currentNotificationPosition++;
			}
		}

		notifications.erase(std::remove_if(notifications.begin(), notifications.end(),
			[now](const Notification& notification) { return now >= notification.endTime; }),
			notifications.end());
	}

private:
	std::vector<Notification> notifications;
	int notificationIdCounter;
	void ShowNotification(int position, const std::string& icon, const std::string& information, const std::string& message, float percentage, ImU32 color) {

		// 1. Obtener el tama�o real de la pantalla (ahora que es din�mica)
		ImVec2 screenSize = ImGui::GetIO().DisplaySize;

		// 2. Calcular dimensiones del contenido
		PushFont(font::inter_medium_widget);
		float textWidth = CalcTextSize(message.c_str()).x + CalcTextSize(information.c_str()).x;
		float windowWidth = textWidth + 85.0f;
		float windowHeight = 40.0f;
		PopFont();

		// 3. POSICI�N: ENCIMA DEL RELOJ (Inferior Derecha)
		float paddingX = 15.0f;      // Distancia desde el borde derecho
		float paddingBottom = 55.0f; // Elevaci�n para saltar la barra de tareas (reloj)
		float spacing = 8.0f;        // Espacio entre notas si hay varias

		// X: Derecha total menos el ancho
		float posX = screenSize.x - windowWidth - paddingX;

		// Y: Abajo total, restamos el padding y multiplicamos hacia ARRIBA
		// (Restar el �ndice hace que la nota 0 sea la de m�s abajo y la 1 aparezca sobre ella)
		float posY = screenSize.y - paddingBottom - windowHeight - (position * (windowHeight + spacing));

		// 4. Configurar ventana
		SetNextWindowPos(ImVec2(posX, posY), ImGuiCond_Always);
		SetNextWindowSize(ImVec2(windowWidth, windowHeight));
		SetNextWindowBgAlpha(0.85f);

		// Usamos Tooltip para asegurar que flote sobre todo
		ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav |
			ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_AlwaysAutoResize |
			ImGuiWindowFlags_Tooltip;

		PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
		PushStyleVar(ImGuiStyleVar_WindowRounding, 6.f);
		PushStyleColor(ImGuiCol_WindowBg, GetColorU32(c::element::info_bar::filling));

		if (Begin(("##NOTIFY_" + std::to_string(position)).c_str(), nullptr, flags)) {
			ImVec2 pos = GetWindowPos();
			float duePercentage = 100.0f - percentage;

			// Barra de carga sutil
			PushStyleVar(ImGuiStyleVar_Alpha, 0.2f);
			GetForegroundDrawList()->AddRectFilled(pos, pos + ImVec2(windowWidth * (duePercentage / 100.0f), windowHeight), GetColorU32(color), 6.f);
			PopStyleVar();

			// Icono y textos (Tu dise�o original)
			edited::RenderTextColor(font::icomoon, pos, pos + ImVec2(40, 40), GetColorU32(color), icon.c_str(), ImVec2(0.52f, 0.52f));
			edited::RenderTextColor(font::inter_medium_widget, pos + ImVec2(40, 0), pos + ImVec2(windowWidth, 40), GetColorU32(color), message.c_str(), ImVec2(0.0f, 0.5f));
			edited::RenderTextColor(font::inter_medium_widget, pos + ImVec2(CalcTextSize(message.c_str()).x + 45, 0), pos + ImVec2(windowWidth, 40), GetColorU32(c::element::text_active), information.c_str(), ImVec2(0.0f, 0.5f));
		}
		End();

		PopStyleColor(1);
		PopStyleVar(2);
	}
};

// --- [ FUNCIONES DE TIEMPO Y FECHA ] ---
static int64_t timeuptd = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();

std::string tm_to_readable_time(tm ctx) {
	std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
	std::time_t now_c = std::chrono::system_clock::to_time_t(now);
	int days_remaining = std::difftime(std::mktime(&ctx), now_c) / (60 * 60 * 24);
	return std::to_string(days_remaining);
}

std::string tm_to_readable_time2(tm ctx) {
	char buffer[80];
	strftime(buffer, sizeof(buffer), "%m/%d/%y", &ctx);
	return std::string(buffer);
}

static std::time_t string_to_timet(std::string timestamp) {
	return (time_t)strtol(timestamp.c_str(), NULL, 10);
}

static std::tm timet_to_tm(time_t timestamp) {
	std::tm context;
	localtime_s(&context, &timestamp);
	return context;
}

std::string GetCurrentDateDDMMYY() {
	auto now = std::chrono::system_clock::now();
	std::time_t t = std::chrono::system_clock::to_time_t(now);
	std::tm tm{};
	localtime_s(&tm, &t);
	std::ostringstream oss;
	oss << std::put_time(&tm, "%d/%m/%y");
	return oss.str();
}

std::string FormatExpiryDate(const std::string& timestampStr) {
	if (timestampStr.empty() || !std::all_of(timestampStr.begin(), timestampStr.end(), ::isdigit)) return "Invalid timestamp";
	std::time_t expiryTime = std::stoll(timestampStr);
	std::tm* tm = std::localtime(&expiryTime);
	if (!tm) return "Invalid time";
	char buffer[64];
	std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", tm);
	return std::string(buffer);
}


int lag1, lag2, lag3, lag4, lag5, lag6, lag7, lag8, lag9, lag10, lag11, lag12, lag13, lag14, lag15;
float lag111 = 1.0f;
float lagTimeV2 = 3.0f;
float lagrework = 1.0f;

inline namespace YorzenEsp
{

	int BoxThickness = 1.5f;
	int LineW = 7.f;
	int LineThickness = 1.0f;
	int BonesThickness = 1.5f;

	inline namespace FovX
	{
		bool ShowFov = true;
		bool ShowCrosshair;
		inline ImVec4 ColorFov = ImColor(255, 255, 255);
		inline ImVec4 ColorCrosshair = ImColor(255, 255, 255);
	}

	inline namespace Line
	{
		bool EspLine = false;
		static int linePos = 0;
		inline ImVec4 LineColor = ImColor(255, 255, 255);
	}
	inline namespace Box
	{
		inline ImVec4 Colorbox = ImColor(255, 255, 255);
		static int boxStyle = 0;
	}
	inline namespace Health
	{
		static int healthSide = 2;
		static float healthValue = 75.f;
		static bool draggingHealth = false;
		static int ghostSide = healthSide;
		auto Lerp = [](float a, float b, float t) {
			return a + (b - a) * t;
			};
	}
	inline namespace Bones
	{
		bool rgbMode = false;
	}
	inline namespace Name
	{
		bool ESPnames = false;
		static int nameSide = 0;
		static int ghostSideName = 0;
		static bool draggingName = false;
		static std::string previewName = "Enemy_Bot";
		inline ImVec4 nameColor = ImColor(255, 255, 255);
	}
	inline namespace Distance
	{
		bool ESPDisctancia = false;
		static int distanceSide = 0;
		static int ghostSideDistance = 0;
		static bool draggingDistance = false;
		static float previewDistance = 123.0f;
		inline ImVec4 DistanciaC = ImColor(255, 255, 255);
	}
	inline namespace WeaponName
	{
		bool ESPWeaponName = false;
		int weaponNameSide = 1;   // 0=Arriba, 1=Abajo, 2=Izquierda, 3=Derecha
		int ghostSideWeaponName = 1;
		bool draggingWeaponName = false;
		inline ImVec4 weaponColorN = ImColor(255, 255, 255);

	}
	inline namespace WeaponIcon
	{
		bool ESPWeaponIcon = false;
		int weaponIconSide = 1;   // 0=Arriba, 1=Abajo, 2=Izquierda, 3=Derecha
		int ghostSideWeaponIcon = 1;
		bool draggingWeaponIcon = false;
		inline ImVec4 weaponColorI = ImColor(255, 255, 255);
	}

	bool EspConfig = false;

	inline namespace Cheat
	{

		static float speedValue = 17.0f;

		bool SpeedCheck = false;
		bool TpBaseCheck;
		bool TpEnemyCheck;
		bool SPJoystickCheck;
		bool PullCheck;
		bool UpCheck;
		bool TeleKCheck;

		bool FlyWall;
		bool UnderPlayer;
		bool Rapidfall;

		bool TpWall;
		bool TpSpawnKiller;
		bool PlayerZ;
		bool MagnetKiller;
		bool NotFlyHack;

		bool AimPlayerX7;


		// othros

		bool g_haveMatrix = false;
		bool teleportOnce = false;
		bool foundTeleportTarget = false;

	}

}




static float smoothFactor = 0.0f;
bool isProcessingEntities = false;

static bool PuntoESP = false;
static bool RevemoSound = true;
bool AimPrediction = false;
bool YorzenEspEnabled = false;
static bool PuntoLastESP = false;
static bool alreadyReplaced = false;
static auto clickStartTime = std::chrono::steady_clock::time_point();
static bool ShowTeam = false;
static bool ShowInvis = false;
static bool ShowWukongOrion = true;
static bool selfMarkInitialized = false;

bool specter_active;

static bool xd2 = false;
bool isVisible = false;

bool MagnetBala = false;
float LimiteDistanciaMagnet = 3.5f;
bool HabilitarJuntarTodos;
bool magnetEstabaActivo = false;
float FuerzaMagnetJuntar = 1.f;
bool NewBucleSilent = false;

static bool magnetActivado = false;
static bool clickIzquierdoPrevio = false;
static bool clickDerechoPrevio = false;

static float TpWallDistance = 1.5f;
int teleportDelay = 1.0f;

std::chrono::steady_clock::time_point lastFireTime;
const int fireCooldownMs360 = 100; // Ajusta este valor seg�n necesites
float PullDis = 300.0f; // Distancia m�xima para pull
float PullFov = 900.0f; // FOV para el pull
float pullTime = 0.0f;
float suavidad360 = 2.0f; // Factor de suavidad

int RadioMagnet = 200.0f;

int maxDistance = 500;
int fireCooldownMs = 300;
int TpDistance = 180.0f;

int g_windowWidth = GetSystemMetrics(SM_CXSCREEN);
int g_windowHeight = GetSystemMetrics(SM_CYSCREEN);

std::string ByPassLogs = "";

std::string EspADB = "/YorzenDev";


inline namespace YorzenMain
{
	bool Auth = false;
	bool Login = true;
	bool Login_Window = true;
	bool Verify = true;
	bool EspMode;
	bool EnabledEsp = false;
	bool Status;
}


static bool Remember = true;
static bool logn;
static bool regst;
static bool keyauth;

inline namespace YorzenParticle
{
	bool Enabldparticle;
}

inline namespace YorzenEtc
{
	bool ModoStreamer;
	bool BlockInternet;
}

static float flywallOffset = 1.5f;

inline namespace YorzenActive
{
	bool FlyWallCheck;
	bool WallHack1Check;
	bool WallHack2Check;
	bool WallHack3Check;
	bool WallHack4Check;

	bool TPInfinitoC;
	bool SilentLagC;
	bool GlitchLag;
	bool FakeV3;
	bool FakeV2;
	bool WallHackOffset;
	bool SpeedInfxd;
	bool WallHackAC;
}

inline namespace YorzenKey
{
	// Checkbox
	bool HideMenuCheck = true;
	bool AimbotExtCheck;
	bool FakeLagCheck;
	bool FreezeLagCheck;
	bool SilentLagCheck;
	bool TpInfinitoCheck;
	bool GhostLagCheck;
	bool GlitchLagCheck;
	bool ClosedCheck;
	bool FakeNew1Check; // v3.3
	bool FakeNew2Check; // v2.2

	bool FlyWallCheck; // fly wall
	bool FlyWall1Check; // under
	bool FlyWall2Check; // rapid
	bool CacheCheck;
	bool WallHack1Check; // n32
	bool WallHack2Check; // p64
	bool WallHack3Check; // offset
	bool WallHack4Check; // max
	bool WallHack5Check; // x86

	bool SPJoystickCheck;
	bool SpeedCheck;
	bool TpBaseCheck;
	bool TpEnemyCheck;
	bool SpeedInfChekc;
	bool UpCheck;
	bool TeleKCheck;
	bool PullCheck;
	bool ZCheck;
	bool FlyHackCheck;
	bool CamaraJipiCheck;

	bool TpWallCheck;
	bool TpSpawn;
	bool MagnetCheck;

	// Keybind
	int HideMenuKey = VK_INSERT;
	int AimbotExtKey;
	int CacheKey;
	int AimPlayerX;
	int ClosedKey = VK_DELETE;

	int FakeLagKey;
	int CamaraJipiKey;
	int FreezeLagKey;
	int SilentLagKey;
	int TPInfinitoKey;
	int GlitchLagKey;
	int GhostLagKey;

	int FakeNewV3Key; // v3.3
	int FakeNewV2Key; // v2.2

	int FlyWallKey;
	int FlyWall1Key;
	int FlyWall2Key;
	int WallHack1Key;
	int WallHack2Key;
	int WallHack3Key;
	int WallHack4Key;
	int WallHack5Key;

	int SpeedInfKey;

	int FlyHackKey;

	int SpeedKey;
	int TpBaseKey;
	int TpEnemyKey;
	int UpKey;
	int TeleKKey;
	int PullKey;

	int SPJoystickKey;

	int TpWallKey;
	int TpSpawnKey;
	int ZKey;
	int MagnetKey;


}


inline namespace YorzenCheck
{
	bool AimbotRage;
	bool AimbotRage2;
	bool AimbotPlayer;
	bool AimbotRotation;
	bool AimbotPlayerX;
	bool AimbotPlayerX2;
	bool AimSniper;
	bool QuickSniper;
	bool DelaySniper;
	bool ScopeSniper;
	bool BugCamara;
	bool DamageFake;
	bool AutoFreezelag;
	bool FastReload;
	bool NoRecoil;
	bool SilentHook;
	bool SilentHookG;
	bool RapidFall;
	bool AgressiveHook;
	bool InfiniteBullents;
	bool MedikitFast;
	bool InstantFire;
	bool MacroOffset;
	bool SpeedFire;
	bool VisionHack;
	bool NightMode;

	bool ByPassEmulator;
	bool SilentCheat;
	bool AntiBlacklist;
	bool AntiBan;
	bool DetectByPass;

	bool AimSilentHookX;

	bool g3siedkcheroesp = true;

	bool AimbotAI;

}

static float attractionStrength = 0.85f;
static float smoothness = 0.020f;



std::string EspNameStr = "[BOT] ";

inline namespace YorzenCombo
{
	static int bypass_combo = 1;
	const char* bypass_list[] = { "Normal", "Max", "x86" };

	static int aimbot_combo = 1;
	const char* aimbot_list[] = { "Head", "Neck", "Leggit" };

	static int rotation_combo;
	const char* rotation_list[] = { "Head", "Neck", "Chest" };

	static int silent_combo;
	const char* silent_list[] = { "Normal", "360", "Fov Ultra" };

	static int bypass2_combo;
}

int linePosition = 0;
int lineType = 0;
int VidaType = 0;
int MushromTipe = 0;
int ShieldTipe = 0;
int BoxType = 0;

const char* items1[] = { "Up", "Center", "Down" };
const char* items2[] = { "Line Z ", "Curve", "Stair" };
const char* items4[] = { "Below", "Right", "Left" };
const char* items3[] = { "Box", "Corned" };
const char* items5[] = { "Right", "Left", "Below" };
const char* items6[] = { "Left", "Right", "Below" };

ImVec4 lineColor = ImVec4(1.0f, 1.0f, 1.0f, 1.0f); // Blanco por defecto
ImU32 invisibleColor = IM_COL32(160, 32, 240, 200);
ImVec4 BoxColor = ImVec4(1.0f, 1.0f, 1.0f, 1.0f); // Blanco por defecto
ImVec4 WeaponsColor = ImVec4(1.0f, 1.0f, 1.0f, 1.0f); // Blanco
ImVec4 bonesColor = ImVec4(255, 182, 193, 255); // Rosa claro
ImVec4 bonesColorCIRCULOS = ImVec4(0, 128, 255, 255);
ImVec4 fovColor = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
ImVec4 crosshairColor = ImVec4(0.0f, 0.0f, 1.0f, 1.0f); // Blanco
ImVec4 userColorAmarillo = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

bool EspSound = false;
bool ESPBones = false;
bool ESPDisctanc = true;
bool ESPNameZ = false;
bool ESPClan = false;
bool ESPClanID = false;
bool ESPID = false;
bool ESPRango = false;
bool EspText = false;
bool EspLineZ = false;
bool ESPHealth = false;
bool ESPMushrom = false;
bool ESPShield = false;
bool EspBox = false;
bool EspWeaponsICON = false;
bool EspWeaponsICONHD = false;
bool EspWeaponsTex = false;
bool TrazoHopper = true;
bool EspRadar360 = false;
bool radar = false;

float radarX = 57.5f;
float radarY = 35.4f;
float radarSiceSpace = 200.0f;
float radarRangeSpace = 120.0f;

float ESPRgbSpeed = 1;
float EsplineWidth = 1.5f;

enum class zBool3 {
	True,
	False,
	Unknown
};

zBool3 IsTeamxd = zBool3::Unknown;
bool SHowTeam = false;

static char defaultName[144] = "BOT";  // [BOT]

inline ImVec4 color_edit4 = ImColor(3, 0, 255, 255); // Dise�o Naranja

int Noty = 0;


inline namespace YorzenSliders
{

	static float valueFire = 0.75f;
	static float valuexde = 10.0f;

	float NightIntensity = 0.7f;

	int FovAll = 180;
	int DistanceAll = 150;

	// RAGE
	int FovRage = 180;
	int DistanceRage = 150;
	int delayToHeadMs = 200;
	int DelayHead = 300;

	int FovRotation = 360;
	int DistanceRotation = 150;

	int VisionSlider = 30;
	int SecondsLag = 1;
	int InfinitySliders = 555;

	int EnemyDistance = 0.0f;
	int EnemyDistanceX = 8;
	int EnemySide = 0.0f;

	int UpX = 5;

	int FovHook = 360;
	int DistanceHook = 150;

}

bool part1 = false;
bool part2 = false;
bool part3 = false;
bool part4 = true;
bool part5 = false;


void DrawWorm(ImDrawList* draw_list, ImVec2 center, float size, ImU32 color)
{
	const int num_segments = 10; // N�mero de segmentos para el gusano
	float segment_length = size / num_segments;

	for (int i = 0; i < num_segments; ++i)
	{
		float theta = (float)i / (num_segments - 1) * IM_PI;
		float offset = sinf(theta * 2) * (size * 0.2f); // Oscilaci�n del gusano
		ImVec2 segment_center = ImVec2(center.x + offset, center.y + i * segment_length);
		draw_list->AddCircleFilled(segment_center, segment_length * 0.5f, color);
	}
}

void DrawBlackHole(ImDrawList* draw_list, ImVec2 center, float size, ImU32 color)
{
	const int num_segments = 100; // N�mero de segmentos para el borde del agujero negro
	const float inner_radius = size * 0.3f; // Radio del centro oscuro
	const float outer_radius = size; // Radio del borde

	// Dibuja el borde del agujero negro con un gradiente radial
	static ImVec2 s_bhCircle[100];
	static bool s_bhInit = false;
	if (!s_bhInit)
	{
		for (int i = 0; i < num_segments; ++i)
		{
			float theta = 2.0f * IM_PI * static_cast<float>(i) / static_cast<float>(num_segments);
			s_bhCircle[i] = ImVec2(cosf(theta), sinf(theta));
		}
		s_bhInit = true;
	}
	for (int i = 0; i < num_segments; ++i)
	{
		ImVec2 inner_point(center.x + s_bhCircle[i].x * inner_radius, center.y + s_bhCircle[i].y * inner_radius);
		ImVec2 outer_point(center.x + s_bhCircle[i].x * outer_radius, center.y + s_bhCircle[i].y * outer_radius);
		draw_list->AddLine(inner_point, outer_point, IM_COL32(0, 0, 0, 255));
	}

	// Dibuja el centro del agujero negro
	draw_list->AddCircleFilled(center, inner_radius, IM_COL32(0, 0, 0, 255));
}

void DrawBear(ImDrawList* draw_list, ImVec2 center, float size, ImU32 color)
{
	const float bearHeadSize = size * 0.4f; // Tama�o moderado del cuerpo del osito
	const float earSize = size * 0.2f;      // Tama�o moderado de las orejas

	// Dibuja la cabeza del osito (c�rculo)
	draw_list->AddCircleFilled(center, bearHeadSize, color);

	// Dibuja las orejas del osito (c�rculos)
	draw_list->AddCircleFilled(ImVec2(center.x - bearHeadSize * 0.5f, center.y - bearHeadSize * 0.5f), earSize, color);
	draw_list->AddCircleFilled(ImVec2(center.x + bearHeadSize * 0.5f, center.y - bearHeadSize * 0.5f), earSize, color);

	// Opcionalmente, dibuja ojos y nariz del osito (c�rculos peque�os)
	float eyeSize = size * 0.08f;
	draw_list->AddCircleFilled(ImVec2(center.x - bearHeadSize * 0.2f, center.y - bearHeadSize * 0.2f), eyeSize, IM_COL32(0, 0, 0, 255)); // Ojo izquierdo
	draw_list->AddCircleFilled(ImVec2(center.x + bearHeadSize * 0.2f, center.y - bearHeadSize * 0.2f), eyeSize, IM_COL32(0, 0, 0, 255)); // Ojo derecho
	draw_list->AddCircleFilled(ImVec2(center.x, center.y + bearHeadSize * 0.1f), eyeSize * 1.2f, IM_COL32(0, 0, 0, 255)); // Nariz
}

void DrawHeart(ImDrawList* draw_list, ImVec2 center, float size, ImU32 color)
{
	const int num_segments = 100;
	static ImVec2 s_unitHeart[num_segments];
	static bool s_heartInit = false;
	if (!s_heartInit)
	{
		for (int i = 0; i < num_segments; ++i)
		{
			float theta = 2.0f * IM_PI * static_cast<float>(i) / static_cast<float>(num_segments);
			float s = sinf(theta);
			float hx = 16.0f * s * s * s;
			float hy = -(13.0f * cosf(theta) - 5.0f * cosf(2.0f * theta) - 2.0f * cosf(3.0f * theta) - cosf(4.0f * theta));
			s_unitHeart[i] = ImVec2(hx, hy);
		}
		s_heartInit = true;
	}

	ImVec2 points[num_segments];
	for (int i = 0; i < num_segments; ++i)
	{
		points[i] = ImVec2(center.x + s_unitHeart[i].x * size, center.y + s_unitHeart[i].y * size);
	}

	draw_list->AddConvexPolyFilled(points, num_segments, color);
}

void Heart()
{
	const ImVec2 screen_size = ImGui::GetIO().DisplaySize;
	const int maxX = (screen_size.x > 1.0f) ? static_cast<int>(screen_size.x) : 1;
	const float dt = ImGui::GetIO().DeltaTime;
	ImDrawList* dl = ImGui::GetWindowDrawList();
	const ImU32 accentU32 = ImGui::GetColorU32(c::accent);

	static ImVec2 partile_pos[100];
	static ImVec2 partile_target_pos[100];
	static float partile_speed[100];
	static float partile_size[100];
	static float partile_radius[100];
	static float partile_rotate[100];

	for (int i = 1; i < 50; i++)
	{
		if (partile_pos[i].x == 0 || partile_pos[i].y == 0)
		{
			partile_pos[i].x = static_cast<float>(rand() % maxX + 1);
			partile_pos[i].y = 15.f;
			partile_speed[i] = static_cast<float>(1 + rand() % 35);
			partile_radius[i] = static_cast<float>(rand() % 4);
			partile_size[i] = 1.f;

			partile_target_pos[i].x = static_cast<float>(rand() % maxX);
			partile_target_pos[i].y = screen_size.y * 2.f;
		}

		partile_pos[i] = ImLerp(partile_pos[i], partile_target_pos[i], dt * (partile_speed[i] / 60.f));
		partile_rotate[i] += dt;

		if (partile_pos[i].y > screen_size.y)
		{
			partile_pos[i].x = 0;
			partile_pos[i].y = 0;
			partile_rotate[i] = 0;
		}

		ImGui::ImRotateStart();
		DrawHeart(dl, partile_pos[i], partile_size[i], accentU32);
		dl->AddCircleFilled(partile_pos[i], partile_size[i], accentU32, 1);
		dl->AddShadowCircle(partile_pos[i], 10.f, accentU32, 100.f + partile_size[i], ImVec2(0, 0), 0, 1);
		ImGui::ImRotateEnd(partile_rotate[i]);
	}
}

void Bear()
{
	const ImVec2 screen_size = ImGui::GetIO().DisplaySize;
	const int maxX = (screen_size.x > 1.0f) ? static_cast<int>(screen_size.x) : 1;
	const float dt = ImGui::GetIO().DeltaTime;
	ImDrawList* dl = ImGui::GetWindowDrawList();
	const ImU32 accentU32 = ImGui::GetColorU32(c::accent);

	static ImVec2 particle_pos[100];
	static ImVec2 particle_target_pos[100];
	static float particle_speed[100];
	static float particle_size[100];
	static float particle_rotate[100];

	ImU32 main_color = IM_COL32(150, 75, 0, 255); // Color marr�n para los ositos

	for (int i = 1; i < 50; i++)
	{
		if (particle_pos[i].x == 0 || particle_pos[i].y == 0)
		{
			particle_pos[i].x = rand() % (int)screen_size.x + 1;
			particle_pos[i].y = 15.f;
			particle_speed[i] = 1 + rand() % 35;
			particle_size[i] = 20.f; // Tama�o moderado del osito

			particle_target_pos[i].x = rand() % (int)screen_size.x;
			particle_target_pos[i].y = screen_size.y * 2;
		}

		particle_pos[i] = ImLerp(particle_pos[i], particle_target_pos[i], dt * (particle_speed[i] / 60.f));
		particle_rotate[i] += dt;

		if (particle_pos[i].y > screen_size.y)
		{
			particle_pos[i].x = 0;
			particle_pos[i].y = 0;
			particle_rotate[i] = 0;
		}

		ImGui::ImRotateStart();
		DrawBear(dl, particle_pos[i], particle_size[i], accentU32);
		/* Opcionalmente, puedes a�adir un efecto de resplandor alrededor del osito */
		ImGui::GetWindowDrawList()->AddCircleFilled(particle_pos[i], particle_size[i] * 0.4f, ImGui::GetColorU32(c::accent), 1);
		ImGui::GetWindowDrawList()->AddShadowCircle(particle_pos[i], 8.f, ImGui::GetColorU32(c::accent), 100.f + particle_size[i], ImVec2(0, 0), 0, 1);
		ImGui::ImRotateEnd(particle_rotate[i]);
	}
}

void Trinage_background()
{
	const ImVec2 screen_size = ImGui::GetIO().DisplaySize;
	const int maxX = (screen_size.x > 1.0f) ? static_cast<int>(screen_size.x) : 1;
	const float dt = ImGui::GetIO().DeltaTime;
	ImDrawList* dl = ImGui::GetWindowDrawList();
	const ImU32 accentU32 = ImColor(c::accent);

	static ImVec2 partile_pos[100];
	static ImVec2 partile_target_pos[100];
	static float partile_speed[100];
	static float partile_size[100];
	static float partile_radius[100];
	static float partile_rotate[100];

	for (int i = 1; i < 70; i++)
	{
		if (partile_pos[i].x == 0 || partile_pos[i].y == 0)
		{
			partile_pos[i].x = static_cast<float>(rand() % maxX + 1);
			partile_pos[i].y = 15.f;
			partile_speed[i] = static_cast<float>(1 + rand() % 35);
			partile_radius[i] = static_cast<float>(rand() % 4);
			partile_size[i] = static_cast<float>(rand() % 8);

			partile_target_pos[i].x = static_cast<float>(rand() % maxX);
			partile_target_pos[i].y = screen_size.y * 2.f;
		}

		partile_pos[i] = ImLerp(partile_pos[i], partile_target_pos[i], dt * (partile_speed[i] / 60.f));
		partile_rotate[i] += dt;

		if (partile_pos[i].y > screen_size.y)
		{
			partile_pos[i].x = 0;
			partile_pos[i].y = 0;
			partile_rotate[i] = 0;
		}

		ImGui::ImRotateStart();
		dl->AddCircleFilled(partile_pos[i], partile_size[i], accentU32, 1);
		dl->AddShadowCircle(partile_pos[i], 8.f, accentU32, 58.f + partile_size[i], ImVec2(0, 0), 0, 1);
		ImGui::ImRotateEnd(partile_rotate[i]);
	}
}

void BlackHole()
{
	const ImVec2 screen_size = ImGui::GetIO().DisplaySize;
	const int maxX = (screen_size.x > 1.0f) ? static_cast<int>(screen_size.x) : 1;
	const float dt = ImGui::GetIO().DeltaTime;
	ImDrawList* dl = ImGui::GetWindowDrawList();
	const ImU32 accentU32 = ImGui::GetColorU32(c::accent);

	static ImVec2 particle_pos[100];
	static ImVec2 particle_target_pos[100];
	static float particle_speed[100];
	static float particle_size[100];
	static float particle_rotate[100];

	ImU32 main_color = IM_COL32(0, 0, 0, 255); // Color negro para el agujero negro

	for (int i = 1; i < 50; i++)
	{
		if (particle_pos[i].x == 0 || particle_pos[i].y == 0)
		{
			particle_pos[i].x = rand() % (int)screen_size.x + 1;
			particle_pos[i].y = 15.f;
			particle_speed[i] = 1 + rand() % 35;
			particle_size[i] = 40.f; // Tama�o del agujero negro

			particle_target_pos[i].x = rand() % (int)screen_size.x;
			particle_target_pos[i].y = screen_size.y * 2;
		}

		particle_pos[i] = ImLerp(particle_pos[i], particle_target_pos[i], dt * (particle_speed[i] / 60.f));
		particle_rotate[i] += dt;

		if (particle_pos[i].y > screen_size.y)
		{
			particle_pos[i].x = 0;
			particle_pos[i].y = 0;
			particle_rotate[i] = 0;
		}

		ImGui::ImRotateStart();
		DrawBlackHole(dl, particle_pos[i], particle_size[i], main_color);
		/* Opcionalmente, puedes a�adir un efecto de resplandor alrededor del agujero negro */
		ImGui::GetWindowDrawList()->AddCircleFilled(particle_pos[i], particle_size[i] * 0.1f, ImGui::GetColorU32(c::accent), 1);
		ImGui::GetWindowDrawList()->AddShadowCircle(particle_pos[i], 15.f, ImGui::GetColorU32(c::accent), 100.f + particle_size[i], ImVec2(0, 0), 0, 1);
		ImGui::ImRotateEnd(particle_rotate[i]);
	}
}

void Worm()
{
	const ImVec2 screen_size = ImGui::GetIO().DisplaySize;
	const int maxX = (screen_size.x > 1.0f) ? static_cast<int>(screen_size.x) : 1;
	const float dt = ImGui::GetIO().DeltaTime;
	ImDrawList* dl = ImGui::GetWindowDrawList();
	const ImU32 accentU32 = ImGui::GetColorU32(c::accent);

	static ImVec2 particle_pos[100];
	static ImVec2 particle_target_pos[100];
	static float particle_speed[100];
	static float particle_size[100];
	static float particle_rotate[100];

	ImU32 main_color = IM_COL32(0, 255, 0, 255); // Verde para los gusanos

	for (int i = 1; i < 50; i++)
	{
		if (particle_pos[i].x == 0 || particle_pos[i].y == 0)
		{
			particle_pos[i].x = rand() % (int)screen_size.x + 1;
			particle_pos[i].y = 15.f;
			particle_speed[i] = 1 + rand() % 35;
			particle_size[i] = 30.f; // Tama�o del gusano

			particle_target_pos[i].x = rand() % (int)screen_size.x;
			particle_target_pos[i].y = screen_size.y * 2;
		}

		particle_pos[i] = ImLerp(particle_pos[i], particle_target_pos[i], dt * (particle_speed[i] / 60.f));
		particle_rotate[i] += dt;

		if (particle_pos[i].y > screen_size.y)
		{
			particle_pos[i].x = 0;
			particle_pos[i].y = 0;
			particle_rotate[i] = 0;
		}

		ImGui::ImRotateStart();
		DrawWorm(dl, particle_pos[i], particle_size[i], accentU32);

		dl->AddCircleFilled(particle_pos[i], particle_size[i] * 0.3f, accentU32, 1);
		dl->AddShadowCircle(particle_pos[i], 8.f, accentU32, 100.f + particle_size[i], ImVec2(0, 0), 0, 1);
		ImGui::ImRotateEnd(particle_rotate[i]);
	}
}

void LoadLicense()
{
	CreateDirectory("C:\\Windows\\Regedit", NULL);

	std::ifstream fin("C:\\Windows\\Regedit\\" + cfgRemember + "_license.ini");

	if (fin.is_open())
	{
		fin >> var::Username;

		fin.close();
	}
}
void LoadLicense2()
{
	CreateDirectory("C:\\Windows\\Regedit", NULL);

	std::ifstream fin("C:\\Windows\\Regedit\\" + cfgRememberx + "_licensex.ini");

	if (fin.is_open())
	{
		fin >> var::Password;

		fin.close();
	}
}

void SaveLicense(const char* username)
{
	CreateDirectory("C:\\Windows\\Regedit", NULL);

	std::ofstream fout;
	fout.open("C:\\Windows\\Regedit\\" + cfgRemember + "_license.ini");

	fout << var::Username << "\n";

	fout.close();
}

void SaveLicense2(const char* password)
{
	CreateDirectory("C:\\Windows\\Regedit", NULL);

	std::ofstream fout;
	fout.open("C:\\Windows\\Regedit\\" + cfgRememberx + "_licensex.ini");

	fout << var::Password << "\n";

	fout.close();
}

// --- [ FUNCIONES DE SISTEMA Y PROCESOS ] ---

void KillProcessByName(const std::string& processName) {
	HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (hSnap == INVALID_HANDLE_VALUE) return;
	PROCESSENTRY32 pe;
	pe.dwSize = sizeof(PROCESSENTRY32);
	if (Process32First(hSnap, &pe)) {
		do {
			if (_stricmp(pe.szExeFile, processName.c_str()) == 0) {
				HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, pe.th32ProcessID);
				if (hProcess) {
					TerminateProcess(hProcess, 0);
					CloseHandle(hProcess);
				}
				break;
			}
		} while (Process32Next(hSnap, &pe));
	}
	CloseHandle(hSnap);
}

void KillHDAdbProcesses() {
	HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (snapshot != INVALID_HANDLE_VALUE) {
		PROCESSENTRY32W processEntry;
		processEntry.dwSize = sizeof(PROCESSENTRY32W);
		if (Process32FirstW(snapshot, &processEntry)) {
			do {
				if (std::wstring(processEntry.szExeFile) == L"HD-Adb.exe") {
					HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, processEntry.th32ProcessID);
					if (hProcess) {
						TerminateProcess(hProcess, 0);
						CloseHandle(hProcess);
					}
				}
			} while (Process32NextW(snapshot, &processEntry));
		}
		CloseHandle(snapshot);
	}
}


