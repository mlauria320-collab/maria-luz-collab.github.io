#include "CTcpServer.h"

#ifdef WINDOWS
#include <conio.h>
#endif

#ifdef WINDOWS
// Need to link with Ws2_32.lib
#pragma comment (lib, "Ws2_32.lib")
// #pragma comment (lib, "Mswsock.lib")
#endif

CTcpServer::CTcpServer()
{
    //ctor
    this->_addrLen = sizeof(_peerAddr);
    this->_clientSocket = INVALID_SOCKET;
    this->_listenSocket = INVALID_SOCKET;
    this->_onClienConnected = nullptr;
    this->_onClienDisconnected = nullptr;
    this->_onClienRcv = nullptr;
    this->_onSocketError = nullptr;

    this->socketReady = false;

}

CTcpServer::~CTcpServer()
{
    if (_listenSocket == INVALID_SOCKET)
        return;

    for (SOCKET s : _srvClientList)
    {
        shutdown(s, SHUTDOWN_BOTH);
        CLOSE_SOCKET(s);
    }

    _srvClientList.clear();

    CLOSE_SOCKET(_listenSocket);

#ifdef _WIN32
    WSACleanup();
#endif
}

#ifdef WINDOWS
bool CTcpServer::Listen(uint16_t port)
{
    if(socketReady){
        lastError = "SOCKET already OPENDED\n";
        return false;
    }

    char portStr[7];
    // Initialize Winsock
    iResult = WSAStartup(MAKEWORD(2,2), &wsaData);
    if (iResult != 0) {
        lastError = "WSAStartup failed with error: " + std::to_string(iResult) + "\n";
        return false;
    }

    ZeroMemory(&hints, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    hints.ai_flags = AI_PASSIVE;

    // Resolve the server address and port
    sprintf(portStr, "%hd", port);
    iResult = getaddrinfo(NULL, portStr, &hints, &result);
    if ( iResult != 0 ) {
        lastError = "getaddrinfo failed with error: " + std::to_string(iResult) + "\n";
        WSACleanup();
        return false;
    }


    // Create a SOCKET for the server to listen for client connections.
    _listenSocket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (_listenSocket == INVALID_SOCKET) {
        lastError = "socket failed with error: " + std::to_string(WSAGetLastError()) + "\n";
        freeaddrinfo(result);
        WSACleanup();
        return false;
    }

    u_long mode = 1; // 1 to enable non-blocking socket
    ioctlsocket(_listenSocket, FIONBIO, &mode);

    // Setup the TCP listening socket
    iResult = bind(_listenSocket, result->ai_addr, (int)result->ai_addrlen);
    if (iResult == SOCKET_ERROR) {
        lastError = "bind failed with error: " + std::to_string(WSAGetLastError()) + "\n";
        freeaddrinfo(result);
        closesocket(_listenSocket);
        WSACleanup();
        return false;
    }

    freeaddrinfo(result);

    iResult = listen(_listenSocket, SOMAXCONN);
    if (iResult == SOCKET_ERROR) {
        lastError = "listen failed with error: " + std::to_string(WSAGetLastError()) + "\n";
        closesocket(_listenSocket);
        WSACleanup();
        return false;
    }

    socketReady = true;

    return true;
}
#endif

#ifdef LINUX
bool CTcpServer::Listen(uint16_t port)
{
    if (socketReady)
    {
        lastError = "SOCKET already OPENED\n";
        return false;
    }

    char portStr[7];

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    hints.ai_flags = AI_PASSIVE;

    snprintf(portStr, sizeof(portStr), "%hu", port);

    iResult = getaddrinfo(nullptr, portStr, &hints, &result);
    if (iResult != 0)
    {
        lastError = std::string("getaddrinfo failed: ") +
                    gai_strerror(iResult) + "\n";
        return false;
    }

    _listenSocket = socket( result->ai_family, result->ai_socktype, result->ai_protocol);

    if (_listenSocket == INVALID_SOCKET)
    {
        lastError = std::string("socket failed: ") +
                    strerror(errno) + "\n";
        freeaddrinfo(result);
        return false;
    }

    // Modo no bloqueante
    int flags = fcntl(_listenSocket, F_GETFL, 0);
    fcntl(_listenSocket, F_SETFL, flags | O_NONBLOCK);

    int opt = 1;
    setsockopt(_listenSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    iResult = bind(_listenSocket, result->ai_addr, result->ai_addrlen);

    if (iResult < 0)
    {
        lastError = std::string("bind failed: ") + strerror(errno) + "\n";

        freeaddrinfo(result);
        close(_listenSocket);
        _listenSocket = INVALID_SOCKET;

        return false;
    }

    freeaddrinfo(result);

    iResult = listen(_listenSocket, SOMAXCONN);
    if (iResult < 0)
    {
        lastError = std::string("listen failed: ") + strerror(errno) + "\n";

        close(_listenSocket);
        _listenSocket = INVALID_SOCKET;

        return false;
    }

    socketReady = true;

    return true;
}
#endif

bool CTcpServer::Close()
{
    if (_listenSocket == INVALID_SOCKET)
        return true;

    for (SOCKET s : _srvClientList)
    {
        shutdown(s, SHUTDOWN_BOTH);
        CLOSE_SOCKET(s);
    }

    _srvClientList.clear();

    CLOSE_SOCKET(_listenSocket);
    _listenSocket = INVALID_SOCKET;

#ifdef _WIN32
    WSACleanup();
#endif

    socketReady = false;

    return true;
}

void CTcpServer::SetOnClientRecv(std::function<void(SOCKET s, char* buf, int length)>f)
{
    this->_onClienRcv = f;
}

void CTcpServer::SetOnClientConnected(std::function<void(SOCKET s)>f)
{
    this->_onClienConnected = f;
}

void CTcpServer::SetOnClientDisconnected(std::function<void(SOCKET s)>f)
{
    this->_onClienDisconnected = f;
}

void CTcpServer::SetOnSocketError(std::function<void(SOCKET s)>f)
{
    this->_onSocketError = f;
}

void CTcpServer::Send(SOCKET s, char* buf, int length)
{
    iSendResult = send(s, buf, length, 0);

    if (iSendResult < 0){
        lastError = "send failed with error: "
                  + std::to_string(SOCKET_LAST_ERROR())
                  + "\n";

        if (_onSocketError)
            _onSocketError(s);

        for (size_t i = 0; i < _srvClientList.size(); i++)
        {
            if (_srvClientList[i] == s)
            {
                _srvClientList.erase(_srvClientList.begin() + i);
                break;
            }
        }

        CLOSE_SOCKET(s);
    }
}

bool CTcpServer::ClientClose(SOCKET s)
{
    shutdown(s, SHUTDOWN_BOTH);
    CLOSE_SOCKET(s);

    return true;
}

void CTcpServer::GetPeerData(SOCKET s, char* ipPeer, uint16_t* portPeer)
{
    if (getpeername(s, (struct sockaddr *)&_peerAddr, &_addrLen) == 0) {
        stpcpy(ipPeer, inet_ntoa(_peerAddr.sin_addr));
        *portPeer = ntohs(_peerAddr.sin_port);
    } else {
        lastError = "getpeername failed\n";
        ipPeer = nullptr;
        portPeer = nullptr;
    }
}

std::string CTcpServer::GetSvrLastError() const
{
    return lastError;
}

void CTcpServer::SplitRequest(const std::string& request)
{
//    std::map<std::string, std::string>aux;
    std::string strKey, strValue;
    int i = 0;
    char c = '\0';
    bool isKey = true;

    reqHdr.clear();
    reqBody = "";

    strValue = "";
    while(!(c=='\r' && request.at(i)=='\n')){
        if(request.at(i) == ' '){
            if(isKey){
                reqHdr.insert({"Method:", strValue});
                isKey = false;
            }
            else
                reqHdr.insert({"Endpoint:", strValue});
            strValue = "";
        }
        else
            strValue.push_back(request.at(i));
        c = request.at(i++);
    }
    reqHdr.insert({"Version:", strValue});

    strKey = "";
    strValue = "";
    isKey = true;
    while(!(c=='\n' && request.at(i)=='\r')){
        if(request.at(i) == '\r'){
            isKey = true;
            reqHdr[strKey] = strValue;
            strKey = "";
            strValue = "";
        }
        else{
            if(request.at(i)== ' ')
                isKey = false;
            else{
                if(request.at(i)!='\n' && request.at(i)!='\r'){
                    if(isKey)
                        strKey.push_back(request.at(i));
                    else
                        strValue.push_back(request.at(i));
                }
            }
        }
        c = request.at(i++);
    }

    auto it = reqHdr.find("Content-Length:");
    if(it != reqHdr.end()){
        reqBody = request.substr(i+2, stoi(reqHdr["Content-Length:"]));
    }
}

std::string CTcpServer::GetBody()
{
    return reqBody;
}

std::map<std::string, std::string> CTcpServer::GetRequestHeader()
{
    return reqHdr;
}

void CTcpServer::Task()
{
    _clientSocket = accept(_listenSocket, NULL, NULL);
    if (_clientSocket == INVALID_SOCKET)
        iResult = SOCKET_LAST_ERROR();
    else {
        #ifdef windows
        u_long mode = 1;
        ioctlsocket(_clientSocket, FIONBIO, &mode);
        #endif

        #ifdef LINUX
            int flags = fcntl(_clientSocket, F_GETFL, 0);
            fcntl(_clientSocket, F_SETFL, flags | O_NONBLOCK);
        #endif

        _srvClientList.push_back(_clientSocket);
        if(_onClienConnected)
            _onClienConnected(_clientSocket);
    }


    if(SOCKET_WOULD_BLOCK != iResult) {
        lastError = "accept failed with error: " + std::to_string(iResult) + "\n";
        if(_onSocketError)
            _onSocketError(0);
        return;
    }

    for(int i=0; i<(int)_srvClientList.size(); i++) {
        iResult = recv(_srvClientList.at(i), recvbuf, recvbuflen, 0);
        if (iResult > 0) {
            if(_onClienRcv)
                _onClienRcv(_srvClientList.at(i), recvbuf, iResult);
        }
        else {
            if (iResult == 0) {
                if(_onClienDisconnected){
                    _onClienDisconnected(_srvClientList.at(i));
                    _srvClientList.erase(_srvClientList.begin() + i);
                }
            }
            else  {
                if(SOCKET_WOULD_BLOCK != SOCKET_LAST_ERROR()){
                    if(_onSocketError)
                        _onSocketError(_srvClientList.at(i));
                    CLOSE_SOCKET(_srvClientList.at(i));
                    _srvClientList.erase(_srvClientList.begin() + i);
                }
            }
        }
    }
}
