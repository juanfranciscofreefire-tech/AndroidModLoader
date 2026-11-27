#include <mod/amlmod.h>
#include <mod/logger.h>

MYMOD(net.juan.iacompanion, Juan IA, 0.1, Juan)
NEEDGAME(com.rockstargames.gtasa)

ON_MOD_LOAD()
{
    logger->SetTag("JuanIA");
    logger->Info("Mod cargado");
}
