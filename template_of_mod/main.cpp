#include <mod/amlmod.h>
#include <mod/logger.h>
#include <aml-psdk/game_sa/plugin.h>
#include <aml-psdk/game_sa/entity/PlayerPed.h>
#include <aml-psdk/game_sa/utils/ThreadSyncer.h>
#include <thread>
#include <string>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

MYMOD(net.juan.iacompanion, Juan IA, 0.4, Juan)
NEEDGAME(com.rockstargames.gtasa)

static const char* LOGFILE = "/sdcard/Android/data/com.rockstargames.gtasa/files/juan_ordenes.txt";

static void Log(const std::string& s)
{
    FILE* f = fopen(LOGFILE, "a");
    if(f) { fprintf(f, "%s\n", s.c_str()); fclose(f); }
}

static void DoCommand(std::string cmd)
{
    CPlayerPed* player = FindPlayerPed(0);
    if(!player) { Log("sin jugador"); return; }

    if(cmd == "RECLUTAR")
    {
        CPed* target = player->m_pPlayerTargettedPed;
        if(target) { player->MakeThisPedJoinOurGroup(target); Log("reclutado"); }
        else Log("RECLUTAR: no hay nadie apuntado");
    }
    else if(cmd == "SEGUIR")
    {
        player->TellGroupToStartFollowingPlayer(true, false, true);
        Log("grupo: seguir");
    }
    else if(cmd == "QUEDARSE")
    {
        player->TellGroupToStartFollowingPlayer(false, false, true);
        Log("grupo: quedarse");
    }
}

static void ServerThread()
{
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if(srv < 0) { Log("ERROR: no se pudo crear el socket"); return; }
    int yes = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(47800);
    if(bind(srv, (sockaddr*)&addr, sizeof(addr)) < 0) { Log("ERROR: bind fallo"); close(srv); return; }
    if(listen(srv, 4) < 0) { Log("ERROR: listen fallo"); close(srv); return; }
    Log("Servidor listo en 127.0.0.1:47800");
    while(true)
    {
        int cli = accept(srv, nullptr, nullptr);
        if(cli < 0) continue;
        char buf[128];
        ssize_t n = recv(cli, buf, sizeof(buf) - 1, 0);
        if(n > 0)
        {
            buf[n] = 0;
            std::string cmd(buf);
            while(!cmd.empty() && (cmd.back() == '\n' || cmd.back() == '\r')) cmd.pop_back();
            Log("ORDEN: " + cmd);
            ThreadSyncer::PushToMain([cmd]() { DoCommand(cmd); });
        }
        close(cli);
    }
}

ON_MOD_LOAD()
{
    logger->SetTag("JuanIA");
    logger->Info("Mod cargado");
    std::thread(ServerThread).detach();
}
