#include <mod/amlmod.h>
#include <mod/logger.h>
#include <aml-psdk/game_sa/plugin.h>
#include <aml-psdk/game_sa/entity/PlayerPed.h>
#include <aml-psdk/game_sa/ai/PedGroups.h>
#include <aml-psdk/game_sa/ai/tasks/TaskTypes.h>
#include <aml-psdk/game_sa/utils/ThreadSyncer.h>
#include <thread>
#include <string>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

MYMOD(net.juan.iacompanion, Juan IA, 0.6, Juan)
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

    if(cmd == "SEGUIR")
    {
        player->TellGroupToStartFollowingPlayer(true, false, true);
        Log("grupo: seguir");
    }
    else if(cmd == "QUEDARSE")
    {
        player->TellGroupToStartFollowingPlayer(false, false, true);
        Log("grupo: quedarse");
    }
    else if(cmd == "PROTEGER")
    {
        CPedGroup* group = CPedGroups::GetPedsGroup(player);
        if(!group) { Log("PROTEGER: no hay grupo"); return; }

        int armados = 0;
        for(int i = 0; i < 8; ++i)
        {
            CPed* m = group->m_membership.GetMember(i);
            if(m && m != player && m->IsAlive())
            {
                m->GiveWeapon((eWeaponType)28, 300, true);
                ++armados;
            }
        }
        player->TellGroupToStartFollowingPlayer(true, false, true);

        CPed* enemigo = player->m_pPlayerTargettedPed;
        if(!enemigo) enemigo = player->FindPedToAttack();
        if(enemigo && enemigo != player)
        {
            group->PlayerGaveCommand_Attack(player, enemigo);
            Log("PROTEGER: atacar");
        }
        Log("PROTEGER: armados " + std::to_string(armados));
    }
    else if(cmd == "BAJAR")
    {
        CPedGroup* group = CPedGroups::GetPedsGroup(player);
        if(!group) { Log("BAJAR: no hay grupo"); return; }

        player->TellGroupToStartFollowingPlayer(false, false, true);
        int n = 0;
        for(int i = 0; i < 8; ++i)
        {
            CPed* m = group->m_membership.GetMember(i);
            if(m && m != player && m->IsAlive() && m->bInVehicle && m->m_pVehicle)
            {
                CTaskComplexLeaveCar* t = new CTaskComplexLeaveCar(m->m_pVehicle, 0, 0, true, false);
                group->m_intelligence.SetScriptCommandTask(m, *t);
                ++n;
            }
        }
        Log("BAJAR: " + std::to_string(n));
    }
    else if(cmd == "SUBIR")
    {
        CVehicle* veh = FindPlayerVehicle(0, false);
        if(!veh) { Log("SUBIR: no estas en un auto"); return; }
        CPedGroup* group = CPedGroups::GetPedsGroup(player);
        if(!group) { Log("SUBIR: no hay grupo"); return; }

        player->TellGroupToStartFollowingPlayer(true, false, true);
        int n = 0;
        for(int i = 0; i < 8; ++i)
        {
            CPed* m = group->m_membership.GetMember(i);
            if(m && m != player && m->IsAlive() && !m->bInVehicle)
            {
                CTaskComplexEnterCar* t = new CTaskComplexEnterCar(veh, false, false, false, false);
                group->m_intelligence.SetScriptCommandTask(m, *t);
                ++n;
            }
        }
        Log("SUBIR: " + std::to_string(n));
    }
    else
    {
        Log("orden sin programar: " + cmd);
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
