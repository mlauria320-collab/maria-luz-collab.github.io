#ifndef CTCPSERVER_H
#define CTCPSERVER_H

// #define WINDOWS
#define LINUX

#ifdef WINDOWS
    #include <windows.h>
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #define CLOSE_SOCKET(s) closesocket(s)
    #define SOCKET_LAST_ERROR() WSAGetLastError()
    #define SOCKET_WOULD_BLOCK WSAEWOULDBLOCK
    #define SHUTDOWN_BOTH SD_BOTH
#else
    #include <unistd.h>
    #include <sys/socket.h>
    #include <netdb.h>
    #include <cerrno>
    #include <fcntl.h>
    #include <arpa/inet.h>
    
    #define CLOSE_SOCKET(s) close(s)
    #define SHUTDOWN_BOTH SHUT_RDWR

    #define SOCKET_LAST_ERROR() errno

    typedef int SOCKET;
    #define INVALID_SOCKET (-1)
    #define SOCKET_WOULD_BLOCK EWOULDBLOCK
#endif

#include <vector>
#include <functional>
#include <iostream>
#include <string>
#include <cstring>
#include <vector>
#include <stdint.h>
#include <map>


#define DEFAULT_BUFLEN 4096

class CTcpServer
{
    public:
        CTcpServer();
        virtual ~CTcpServer();

        bool Listen(uint16_t port);
        bool Close();

        void SetOnClientRecv(std::function<void(SOCKET s, char *buf, int length)> f);
        void SetOnClientConnected(std::function<void(SOCKET s)> f);
        void SetOnClientDisconnected(std::function<void(SOCKET s)> f);
        void SetOnSocketError(std::function<void(SOCKET s)> f);

        void Send(SOCKET s, char *buf, int length);
        bool ClientClose(SOCKET s);

        void GetPeerData(SOCKET s, char *ipPeer, uint16_t *portPeer);

        std::string GetSvrLastError() const;

        void SplitRequest(const std::string &request);
        std::map<std::string, std::string> GetRequestHeader();
        std::string GetBody();

        void Task();

    protected:

    private:
        std::vector<SOCKET> _srvClientList;
        struct sockaddr_in _peerAddr;
        socklen_t _addrLen;
#ifdef WINDOWS
        WSADATA wsaData;
#endif
        SOCKET _listenSocket;
        SOCKET _clientSocket;

        std::map<std::string, std::string> reqHdr;
        std::string reqBody;

        int iResult;
        struct addrinfo *result = NULL;
        struct addrinfo hints;

        int iSendResult;
        char recvbuf[DEFAULT_BUFLEN];
        int recvbuflen = DEFAULT_BUFLEN;
        bool socketReady;

        std::string lastError;

        std::function<void(SOCKET s, char *buf, int length)> _onClienRcv;
        std::function<void(SOCKET s)> _onClienConnected;
        std::function<void(SOCKET s)> _onClienDisconnected;
        std::function<void(SOCKET s)> _onSocketError;
};
#endif // CTCPSERVER_H
