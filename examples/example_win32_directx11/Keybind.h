// Declaraciones externas necesarias
extern NotificationSystem notificationSystem;
extern std::string TituloVynx;
extern std::string MemoryLogs;

// Función auxiliar para obtener colores
inline ImU32 GetNotificationColor(bool success) {
    return success ? IM_COL32(0, 255, 100, 255) : IM_COL32(255, 50, 50, 255);
}

void StartCode()
{
	//tp base
	if (GetAsyncKeyState(YorzenKey::TpBaseKey) & 1)
	{
		YorzenEsp::Cheat::TpBaseCheck = !YorzenEsp::Cheat::TpBaseCheck;
		nameop = "Tp to Base";

		if (YorzenEsp::Cheat::TpBaseCheck) {
			TptoplayerActivate = true;
			MemoryLogs = nameop + " - Enabled";
			notificationSystem.AddNotification(ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000, GetNotificationColor(true));
			sndPlaySoundA("C:\\Windows\\ACTIVADA.wav", SND_ASYNC | SND_FILENAME); // Activado
		}
		else {
			TptoplayerActivate = false;
			MemoryLogs = nameop + " - Disabled";
			notificationSystem.AddNotification(ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000, GetNotificationColor(false));
			sndPlaySoundA("C:\\Windows\\0mfa5z.wav", SND_ASYNC | SND_FILENAME);   // Desactivado
		}
	}
	

	// Clear Esp

	if (GetAsyncKeyState(YorzenKey::CacheKey) & 1)
	{
		ClearEspCacheZ();
	}


	//Pull enemy
	if (GetAsyncKeyState(YorzenKey::PullKey) & 1)
	{
		YorzenEsp::Cheat::PullCheck = !YorzenEsp::Cheat::PullCheck;
		nameop = "Pull Enemy";

		if (YorzenEsp::Cheat::PullCheck) {
			MemoryLogs = nameop + "  -  Enabled";
			notificationSystem.AddNotification(ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000, GetNotificationColor(true));
			sndPlaySoundA("C:\\Windows\\ACTIVADA.wav", SND_ASYNC | SND_FILENAME); // Activado
		}
		else {
			MemoryLogs = nameop + "  -  Disabled";
			notificationSystem.AddNotification(ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000, GetNotificationColor(false));
			sndPlaySoundA("C:\\Windows\\0mfa5z.wav", SND_ASYNC | SND_FILENAME);   // Desactivado
		}
	}
	
}

void StartFake()
{
	//Ghost Lag
	if (GetAsyncKeyState(YorzenKey::GhostLagKey) & 0x1) {
		GhostLagHR = !GhostLagHR;
		PuntoESP = !PuntoESP;

		std::string nameop = "GhostLag";

		if (GhostLagHR) {
			CreateThread(nullptr, 0, ThreadGhostLag, nullptr, 0, nullptr);
			GhostLagActivate = true;
			MemoryLogs = nameop + "  -  Enabled";
			notificationSystem.AddNotification(ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000, GetNotificationColor(true));
			sndPlaySoundA("C:\\Windows\\ACTIVADA.wav", SND_ASYNC | SND_FILENAME); // Activado
		}
		else {
			GhostLagActivate = false;
			MemoryLogs = nameop + "  -  Disabled";
			notificationSystem.AddNotification(ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000, GetNotificationColor(false));
			sndPlaySoundA("C:\\Windows\\0mfa5z.wav", SND_ASYNC | SND_FILENAME);   // Desactivado
		}
	};
	

	// TP Infinito
	if (YorzenKey::TpInfinitoCheck)
	{
		if (GetAsyncKeyState(YorzenKey::TPInfinitoKey) & 1)
		{
			TPInfinitoC = !TPInfinitoC;
			PuntoESP = !PuntoESP;

			nameop = "TP Infinito";

			if (TPInfinitoC)
			{
				TpStart();
				/*MemoryLogs = nameop + " - Enabled";
				ImGui::Notification([](ImGuiToast t) { t.set_title(nameop.c_str()); t.set_content("Enabled"); return t; }(ImGuiToast(ImGuiToastType_Success, 4000)));*/
			}
			else
			{
				TpStop();
				/*MemoryLogs = nameop + " - Disabled";
				ImGui::Notification([](ImGuiToast t) { t.set_title(nameop.c_str()); t.set_content("Disabled"); return t; }(ImGuiToast(ImGuiToastType_Error, 4000)));*/			
			}
		}
	}
}