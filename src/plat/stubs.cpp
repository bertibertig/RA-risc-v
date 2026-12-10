/*
 * Stand-ins for the parts of Red Alert that the port leaves out (src/build/omit.txt): modem and serial
 * play, Internet/Westwood Chat, IPX, DDE, the MPEG player. The game still refers to them from menus and
 * the network code, so it must link; every function reports "not available", and the menus that would
 * use them fail the way they did on a PC without a modem or network.
 *
 * The VQA movie player is also stubbed until L6: opening a movie fails, the game skips it.
 */
#include "function.h"
#include "nullmgr.h"
#include "tcpip.h"
#include "ccdde.h"
#include "ipx95.h"
#include "wincomm.h"
#include "modemreg.h"

#include "plat.h"

/* ---- globals defined in the left-out files ------------------------------------------------------------ */
BOOL RA95AlreadyRunning = FALSE;
bool WindowsNT = false;
int ShowCommand;
char ModemRXString[80];
char PlanetWestwoodIPAddress[IP_ADDRESS_MAX] = {"206.154.108.87"};
bool PlanetWestwoodIsHost;
bool Server;
bool ConnectionLost;
bool GameStatisticsPacketSent;
bool SpawnedFromWChat;
void *PacketLater;
WinModemClass *SerialPort;
TcpipManagerClass Winsock;
DDEServerClass DDEServer;

/* ---- Internet / Westwood Chat / statistics ------------------------------------------------------------ */
TcpipManagerClass::TcpipManagerClass(void) { memset((void *)this, 0, sizeof(*this)); }
TcpipManagerClass::~TcpipManagerClass(void) {}
BOOL TcpipManagerClass::Init(void) { return FALSE; }
void TcpipManagerClass::Start_Server(void) {}
void TcpipManagerClass::Start_Client(void) {}
void TcpipManagerClass::Message_Handler(HWND, UINT, UINT, LONG) {}
int TcpipManagerClass::Read(void *, int) { return 0; }
void TcpipManagerClass::Write(void *, int) {}
void TcpipManagerClass::Close(void) {}
void TcpipManagerClass::Set_Host_Address(char *) {}

int Read_Game_Options(char *) { return 0; }
bool Spawn_WChat(bool) { return false; }
void Check_From_WChat(char *) {}
void Register_Game_Start_Time(void) {}
void Register_Game_End_Time(void) {}
void Send_Statistics_Packet(void) {}
bool bSpecialAftermathScenario(const char *) { return false; }

DDEServerClass::DDEServerClass(void) { memset((void *)this, 0, sizeof(*this)); }
DDEServerClass::~DDEServerClass(void) {}
char *DDEServerClass::Get_MPlayer_Game_Info(void) { return NULL; }
void DDEServerClass::Delete_MPlayer_Game_Info(void) {}
void DDEServerClass::Enable(void) {}
void DDEServerClass::Disable(void) {}
int DDEServerClass::Time_Since_Heartbeat(void) { return 0; }
BOOL Send_Data_To_DDE_Server(char *, int, int) { return FALSE; }

/* ---- IPX: the DLL is never loaded, so the function pointers are never called ------------------------- */
IPXInitialiseType IPX_Initialise;
IPXGetOutstandingBuffer95Type IPX_Get_Outstanding_Buffer95;
IPXShutDown95Type IPX_Shut_Down95;
IPXSendPacket95Type IPX_Send_Packet95;
IPXBroadcastPacket95Type IPX_Broadcast_Packet95;
IPXStartListening95Type IPX_Start_Listening95;
bool Load_IPX_Dll(void) { return false; }
void Unload_IPX_Dll(void) {}
int IPX_Open_Socket(unsigned short) { return -1; }
int IPX_Close_Socket(unsigned short) { return -1; }
int IPX_Get_Connection_Number(void) { return 0; }
int IPX_Get_Local_Target(unsigned char *, unsigned char *, unsigned short, unsigned char *) { return -1; }

/* ---- modem and serial port ---------------------------------------------------------------------------- */
NullModemClass::NullModemClass(int numsend, int numreceive, int maxlen, unsigned short magicnum)
	: ConnManClass()
{
	(void)numsend; (void)numreceive; (void)magicnum;
	BuildBuf = NULL;
	MaxLen = maxlen;
	EchoBuf = NULL;
	EchoSize = EchoCount = 0;
}
NullModemClass::~NullModemClass() {}
int NullModemClass::Init(int, int, char *, int, char, int, int, int) { return FALSE; }
int NullModemClass::Delete_Connection(void) { return FALSE; }
int NullModemClass::Num_Connections(void) { return 0; }
int NullModemClass::Init_Send_Queue(void) { return FALSE; }
void NullModemClass::Shutdown(void) {}
void NullModemClass::Set_Timing(unsigned long, unsigned long, unsigned long) {}
int NullModemClass::Send_Message(void *, int, int) { return FALSE; }
int NullModemClass::Get_Message(void *, int *) { return FALSE; }
int NullModemClass::Service(void) { return FALSE; }
int NullModemClass::Num_Send(void) { return 0; }
int NullModemClass::Num_Receive(void) { return 0; }
unsigned long NullModemClass::Response_Time(void) { return 0; }
void NullModemClass::Reset_Response_Time(void) {}
void NullModemClass::Configure_Debug(int, int, int, char **, int, int) {}
#ifdef CHEAT_KEYS
void NullModemClass::Mono_Debug_Print(int, int) {}
#endif
DetectPortType NullModemClass::Detect_Port(SerialSettingsType *) { return PORT_INVALID; }
int NullModemClass::Detect_Modem(SerialSettingsType *, int) { return FALSE; }
DialStatusType NullModemClass::Dial_Modem(char *, DialMethodType, int) { return DIAL_ERROR; }
DialStatusType NullModemClass::Answer_Modem(int) { return DIAL_ERROR; }
int NullModemClass::Hangup_Modem(void) { return FALSE; }
void NullModemClass::Setup_Modem_Echo(void (*)(char)) {}
void NullModemClass::Remove_Modem_Echo(void) {}
void NullModemClass::Print_EchoBuf(void) {}
void NullModemClass::Reset_EchoBuf(void) {}
int NullModemClass::Change_IRQ_Priority(int) { return 0; }
int NullModemClass::Get_Modem_Status(void) { return 0; }

WinModemClass::WinModemClass(void) { memset((void *)((char *)this + sizeof(void *)), 0, sizeof(*this) - sizeof(void *)); }
WinModemClass::~WinModemClass(void) {}
HANDLE WinModemClass::Serial_Port_Open(char *, int, int, int, int, int) { return INVALID_HANDLE_VALUE; }
void WinModemClass::Write_To_Serial_Port(unsigned char *, int) {}
HANDLE WinModemClass::Get_Port_Handle(void) { return INVALID_HANDLE_VALUE; }
void WinModemClass::Set_Modem_Dial_Type(WinCommDialMethodType) {}
unsigned WinModemClass::Get_Modem_Status(void) { return 0; }
void WinModemClass::Set_Serial_DTR(BOOL) {}
int WinModemClass::Get_Modem_Result(int, char *, int) { return 0; }
void WinModemClass::Dial_Modem(char *) {}
int WinModemClass::Send_Command_To_Modem(char *, char, char *, int, int, int) { return 0; }
void WinModemClass::Set_Echo_Function(void (*)(char)) {}
void WinModemClass::Set_Abort_Function(int (*)(void)) {}

ModemRegistryEntryClass::ModemRegistryEntryClass(int) { memset((void *)this, 0, sizeof(*this)); }
ModemRegistryEntryClass::~ModemRegistryEntryClass(void) {}

/* ---- movies (VQA player comes in L6) ------------------------------------------------------------------ */
VQAHandle *VQA_Alloc(void) { return (VQAHandle *)calloc(1, sizeof(VQAHandle)); }
void VQA_Free(VQAHandle *vqa) { free(vqa); }
void VQA_DefaultConfig(VQAConfig *config) { memset(config, 0, sizeof(*config)); }
void VQA_Init(VQAHandle *, long (*)(VQAHandle *, long, void *, long)) {}
long VQA_Open(VQAHandle *, char const *name, VQAConfig *)
{
	plat::log("movie %s skipped (no VQA player yet)", name);
	return VQAERR_OPEN;
}
void VQA_Close(VQAHandle *) {}
long VQA_Play(VQAHandle *, long) { return VQAERR_NONE; }
void VQA_PauseAudio(void) {}
void VQA_ResumeAudio(void) {}

/* ---- misc --------------------------------------------------------------------------------------------- */
void __cdecl Stop_Profiler(void) {}

/* winsock.h declares these with C++ linkage (UTRACKER.CPP) */
unsigned long htonl(unsigned long v) { return __builtin_bswap32((uint32_t)v); }
unsigned long ntohl(unsigned long v) { return __builtin_bswap32((uint32_t)v); }
