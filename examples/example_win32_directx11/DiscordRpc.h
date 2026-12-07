void GhxstlyRpc()
{
    static bool s_rpcInitialized = false;
    if (!s_rpcInitialized)
    {
        DiscordEventHandlers hndl;
        memset(&hndl, 0, sizeof(hndl));
        Discord_Initialize("1462577162270802062", &hndl, 1, NULL);
        s_rpcInitialized = true;
    }

    static ULONGLONG s_lastUpdateMs = 0;
    static std::string s_lastLogs;
    static std::string s_cachedExpiryUser;
    static size_t s_lastSubCount = 0;

    const ULONGLONG nowMs = GetTickCount64();
    const bool logsChanged = (s_lastLogs != MemoryLogs);
    if (!logsChanged && s_lastUpdateMs != 0 && (nowMs - s_lastUpdateMs) < 3000ULL)
        return;

    s_lastUpdateMs = nowMs;
    s_lastLogs = MemoryLogs;

    if (KeyAuthApp.user_data.subscriptions.empty())
        return;

    const auto &sub = KeyAuthApp.user_data.subscriptions.back();
    if (s_cachedExpiryUser.empty() || s_lastSubCount != KeyAuthApp.user_data.subscriptions.size())
    {
        s_lastSubCount = KeyAuthApp.user_data.subscriptions.size();
        s_cachedExpiryUser = "👤 User : " + KeyAuthApp.user_data.username +
                             " | 🗓️ Days left : " + tm_to_readable_time(timet_to_tm(string_to_timet(sub.expiry)));
    }

    static std::string s_stateBuf;
    s_stateBuf = "🕹️ MemoryLogs : " + MemoryLogs;

    DiscordRichPresence discordPresence;
    memset(&discordPresence, 0, sizeof(discordPresence));
    discordPresence.details = s_cachedExpiryUser.c_str();
    discordPresence.state = s_stateBuf.c_str();
    discordPresence.startTimestamp = timeuptd;
    discordPresence.endTimestamp = NULL;
    discordPresence.largeImageKey = "https://i.pinimg.com/736x/62/c1/0a/62c10a04b12c16e636aa40e83c80e949.jpg";
    discordPresence.largeImageText = "Copyright ©MakuCorp Oficial 2026";
    discordPresence.smallImageKey = "https://i.gifer.com/3OWpa.gif";
    discordPresence.smallImageText = "</> Developer: @.mxtews";
    discordPresence.button1_label = "🖥️ Contact Developer 🛠️";
    discordPresence.button1_url = "https://www.tiktok.com/@mxtewz?lang=es-419";
    discordPresence.button2_label = "💰 Compra Aqui 💸 ";
    discordPresence.button2_url = "https://discord.gg/e7aH93URTf";

    Discord_UpdatePresence(&discordPresence);
}