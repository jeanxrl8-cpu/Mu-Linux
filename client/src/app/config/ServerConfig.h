#pragma once
// Mu Bronx - cliente apontando para o servidor do Jean (Radmin)
#ifndef MU_CFG_CONNECT_SERVER_IP
#define MU_CFG_CONNECT_SERVER_IP   "26.164.243.32"
#define MU_CFG_CONNECT_SERVER_PORT 44415
#endif
#ifndef MU_CFG_GAME_SERVER_IP
#define MU_CFG_GAME_SERVER_IP      "26.164.243.32"
#define MU_CFG_GAME_SERVER_PORT    55911
#endif
#ifndef MU_CFG_CUSTOMER_NAME
#define MU_CFG_CUSTOMER_NAME       "MuLinux"
#endif
#ifndef MU_CFG_SERVER_SERIAL
#define MU_CFG_SERVER_SERIAL       "TbYehR2hFUPBKgZj"
#endif
#ifndef MU_CFG_CLIENT_VERSION
#define MU_CFG_CLIENT_VERSION      "0.97.40"
#endif
#ifndef MU_CFG_SERVER_PUBLIC_KEY
#define MU_CFG_SERVER_PUBLIC_KEY   ""
#endif
namespace ServerConfig {
constexpr char           ConnectServerIP[]   = MU_CFG_CONNECT_SERVER_IP;
constexpr unsigned short ConnectServerPort   = MU_CFG_CONNECT_SERVER_PORT;
constexpr char           GameServerIP[]      = MU_CFG_GAME_SERVER_IP;
constexpr unsigned short GameServerPort      = MU_CFG_GAME_SERVER_PORT;
constexpr char           CustomerName[]      = MU_CFG_CUSTOMER_NAME;
constexpr char           ServerSerial[]      = MU_CFG_SERVER_SERIAL;
constexpr char           ClientVersion[]     = MU_CFG_CLIENT_VERSION;
constexpr char           ServerPublicKey[]   = MU_CFG_SERVER_PUBLIC_KEY;
} // namespace ServerConfig
