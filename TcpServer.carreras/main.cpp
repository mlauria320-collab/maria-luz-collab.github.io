#include <iostream>
#include <string>
#include <cstring>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <ctime>
#include "conio2.h"
#include <poll.h>
#include <cerrno>

#include "CTcpServer.h"

std::vector<std::string> StringSplit(const std::string str, const std::string separator);
std::vector<std::string> RequestHeader(const char *request);
void BodySplitJSON(const std::string str);

void OnClientConnect(SOCKET s);
void OnClientDisconnect(SOCKET s);
void OnClientRecv(SOCKET s, char *buf, int length);
bool LeerArchivoCompleto(const std::string& ruta, char*& buffer, size_t& longitud);

std::vector<SOCKET> clientsInfo;
std::vector<SOCKET> clientsAsync;

std::map<std::string, std::string> myJSON;
std::map<SOCKET, std::string> peticionesPendientes;

CTcpServer server1;

int countNum;

struct JugadorRegistrado {
    std::string nombre;
    int posicion;
    int pista;
    int maxJugadores;
    std::string identificador;
    SOCKET socket;
};

struct EstadoAuto {
    double x = 0;
    double y = 0;
    double angulo = 180;
    double velocidad = 75;
    double distancia = 0;
    int vueltas = 0;
    int pista = 1;
    int maxJugadores = 2;
};

std::vector<JugadorRegistrado> jugadoresRegistrados;
std::map<std::string, EstadoAuto> estadosAutos;

const int VUELTAS_OBJETIVO = 2;
const int SEGUNDOS_CUENTA_REGRESIVA = 3;

bool carreraIniciada = false;
bool carreraFinalizada = false;
int pistaActiva = 1;
int ganadorId = 0;
std::string ganadorNombre = "";
long long timestampInicioCarrera = 0;

std::vector<std::string> hdr;
std::vector<std::string> endpoint;

long long ObtenerTiempoActualMs() {
    struct timespec ts {};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<long long>(ts.tv_sec) * 1000LL +
           static_cast<long long>(ts.tv_nsec) / 1000000LL;
}

bool PistaValida(int pista) {
    return (pista >= 1 && pista <= 3);
}

std::string ObtenerRutaPista(int pista) {
    if (!PistaValida(pista)) {
        pista = 1;
    }
    return "HTMLPage/pistas/pista" + std::to_string(pista) + ".svg";
}

double ObtenerDistanciaMeta(int pista) {
    // Distancia total aproximada para 2 vueltas (ajustable según cada SVG)
    switch (pista) {
        case 1: return 3700.0;
        case 2: return 4200.0;
        case 3: return 4700.0;
        default: return 3700.0;
    }
}

std::string ObtenerEtiquetaJugador(int posicion, const std::string& nombreCustom) {
    std::string colorTag;
    switch (posicion) {
        case 1: colorTag = "Rojo"; break;
        case 2: colorTag = "Amarillo"; break;
        case 3: colorTag = "Azul"; break;
        case 4: colorTag = "Verde"; break;
        default: colorTag = "Jugador " + std::to_string(posicion); break;
    }

    if (!nombreCustom.empty() && nombreCustom != "Jugador") {
        return nombreCustom + " (" + colorTag + ")";
    }
    return "Jugador " + colorTag;
}

std::string EscaparJSON(const std::string& texto) {
    std::string salida;
    for (char c : texto) {
        if (c == '"') salida += "\\\"";
        else if (c == '\\') salida += "\\\\";
        else salida += c;
    }
    return salida;
}

std::string ConstruirEstadoCarreraJSON() {
    long long ahoraMs = ObtenerTiempoActualMs();
    long long restanteMs = 0;
    bool enCuentaRegresiva = false;

    if (carreraIniciada && timestampInicioCarrera > ahoraMs) {
        restanteMs = timestampInicioCarrera - ahoraMs;
        enCuentaRegresiva = true;
    }

    return std::string("{\"iniciada\":") + (carreraIniciada ? "true" : "false") +
           ",\"finalizada\":" + (carreraFinalizada ? "true" : "false") +
           ",\"enCuentaRegresiva\":" + (enCuentaRegresiva ? "true" : "false") +
           ",\"cuentaRestanteMs\":" + std::to_string(restanteMs) +
           ",\"vueltasObjetivo\":" + std::to_string(VUELTAS_OBJETIVO) +
           ",\"pista\":" + std::to_string(pistaActiva) +
           ",\"meta\":" + std::to_string(ObtenerDistanciaMeta(pistaActiva)) +
           ",\"ganadorId\":" + std::to_string(ganadorId) +
           ",\"ganadorNombre\":\"" + EscaparJSON(ganadorNombre) + "\"}";
}

bool LeerArchivoCompleto(const std::string& ruta, char*& buffer, size_t& longitud) {
    std::ifstream archivo(ruta, std::ios::binary | std::ios::ate);
    if (!archivo) {
        std::cerr << "Error al abrir el archivo: " << ruta << std::endl;
        buffer = nullptr;
        longitud = 0;
        return false;
    }

    std::streamsize tam = archivo.tellg();
    archivo.seekg(0, std::ios::beg);

    buffer = new char[tam];
    if (!archivo.read(buffer, tam)) {
        std::cerr << "Error al leer el archivo: " << ruta << std::endl;
        delete[] buffer;
        buffer = nullptr;
        longitud = 0;
        return false;
    }

    longitud = static_cast<size_t>(tam);
    return true;
}

bool EnviarTodosLosBytes(SOCKET s, const char* datos, size_t longitud) {
    size_t enviados = 0;

    while (enviados < longitud) {
        ssize_t resultado = send(
            s,
            datos + enviados,
            longitud - enviados,
            0
        );

        if (resultado > 0) {
            enviados += static_cast<size_t>(resultado);
            continue;
        }

        if (resultado == 0) {
            return false;
        }

        if (errno == EINTR) {
            continue;
        }

        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            struct pollfd descriptor {};
            descriptor.fd = s;
            descriptor.events = POLLOUT;

            int listo = poll(&descriptor, 1, -1);

            if (listo > 0) {
                continue;
            }

            if (listo < 0 && errno == EINTR) {
                continue;
            }

            return false;
        }

        return false;
    }

    return true;
}

void EnviarArchivo(SOCKET s, const std::string& ruta, const std::string& tipo) {
    char* fileBuf = nullptr;
    size_t longitud = 0;

    if (!LeerArchivoCompleto(ruta, fileBuf, longitud)) {
        std::string respuesta =
            "HTTP/1.1 404 Not Found\r\n"
            "Content-Length: 0\r\n\r\n";

        EnviarTodosLosBytes(
            s,
            respuesta.c_str(),
            respuesta.size()
        );

        return;
    }

    std::string response_hdr =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: " + tipo + "\r\n"
        "Content-Length: " + std::to_string(longitud) +
        "\r\n\r\n";

    bool encabezadoEnviado = EnviarTodosLosBytes(
        s,
        response_hdr.c_str(),
        response_hdr.size()
    );

    bool archivoEnviado = false;

    if (encabezadoEnviado) {
        archivoEnviado = EnviarTodosLosBytes(
            s,
            fileBuf,
            longitud
        );
    }

    if (!encabezadoEnviado || !archivoEnviado) {
        std::cerr << "Error al enviar archivo: " << ruta << std::endl;
    }

    delete[] fileBuf;
}

void BodySplitJSON(const std::string str) {
    bool isKey;
    std::string key, value;

    myJSON.clear();

    if (str.size() == 0)
        return;

    if (str.at(0) != '{' || str.at(str.size() - 1) != '}')
        return;

    key = "";
    value = "";
    isKey = true;

    for (int i = 1; i < (int)str.size(); i++) {
        if (str.at(i) == ':') {
            isKey = false;

            if (key.size() < 2 ||
                key.at(0) != '"' ||
                key.at(key.size() - 1) != '"') {
                myJSON.clear();
                return;
            }

            key = key.substr(1, key.size() - 2);
            continue;
        }

        if (!isKey && (str.at(i) == ',' || str.at(i) == '}')) {
            isKey = true;

            while (!value.empty() && value.front() == ' ')
                value.erase(0, 1);

            while (!value.empty() && value.back() == ' ')
                value.pop_back();

            myJSON[key] = value;

            key = "";
            value = "";
            continue;
        }

        if (isKey)
            key += str.at(i);
        else
            value += str.at(i);
    }
}

bool EsperarPeticionCompleta(
    SOCKET s,
    char* buf,
    int length,
    std::string& peticionCompleta
) {
    peticionesPendientes[s].append(buf, length);

    std::string& datos = peticionesPendientes[s];

    size_t finEncabezado = datos.find("\r\n\r\n");

    if (finEncabezado == std::string::npos) {
        return false;
    }

    size_t longitudCuerpo = 0;

    std::string encabezados = datos.substr(0, finEncabezado);
    std::istringstream flujo(encabezados);
    std::string linea;

    while (std::getline(flujo, linea)) {
        if (!linea.empty() && linea.back() == '\r') {
            linea.pop_back();
        }

        if (linea.find("Content-Length:") == 0) {
            std::string valor = linea.substr(15);

            try {
                longitudCuerpo = std::stoull(valor);
            }
            catch (...) {
                return false;
            }

            break;
        }
    }

    size_t longitudTotal = finEncabezado + 4 + longitudCuerpo;

    if (datos.size() < longitudTotal) {
        return false;
    }

    peticionCompleta = datos.substr(0, longitudTotal);
    datos.erase(0, longitudTotal);

    if (datos.empty()) {
        peticionesPendientes.erase(s);
    }

    return true;
}

std::vector<std::string> StringSplit(const std::string str, const char separator) {
    int posInit = 0;
    int posFound = 0;
    std::string splitted;
    std::vector<std::string> results;

    while (posFound >= 0) {
        posFound = str.find(separator, posInit);
        splitted = str.substr(posInit, posFound - posInit);
        posInit = posFound + 1;
        results.push_back(splitted);
    }

    return results;
}

std::vector<std::string> RequestHeader(const char *request) {
    std::vector<std::string> aux;
    std::string str;
    int i = 0;
    char c = '\0';

    str = "";
    while (!(c == '\n' && request[i] == '\r')) {
        if (request[i] == '\r') {
            aux.push_back(str);
            str = "";
        }
        else
            str.push_back(request[i]);
        c = request[i++];
    }

    return aux;
}

void OnClientConnected(SOCKET s) {
    char ip[17];
    uint16_t port;

    clientsInfo.push_back(s);

    gotoxy(40, 1);
    printf("CLIENTS COUNT: %02d - %02d", (int)clientsInfo.size(), (int)clientsAsync.size());
    server1.GetPeerData(s, ip, &port);
    gotoxy(40, clientsInfo.size() + 1);
    printf("%16s:%05d|%20s", ip, port, "");
}

void OnClientDisconnected(SOCKET s) {
    peticionesPendientes.erase(s);
    int y;
    char ip[17];
    uint16_t port;

    for (int i = 0; i < (int)clientsInfo.size(); i++) {
        if (clientsInfo.at(i) == s) {
            clientsInfo.erase(clientsInfo.begin() + i);
            break;
        }
    }

    for (int i = 0; i < (int)clientsAsync.size(); i++) {
        if (clientsAsync.at(i) == s) {
            clientsAsync.erase(clientsAsync.begin() + i);
            break;
        }
    }

    gotoxy(40, 1);
    printf("CLIENTS COUNT: %02d - %02d",
           (int)clientsInfo.size(), (int)clientsAsync.size());

    gotoxy(40, clientsInfo.size() + 2);
    printf("%43s", "");

    y = 2;

    for (int i = 0; i < (int)clientsInfo.size(); i++) {
        gotoxy(40, y++);
        server1.GetPeerData(clientsInfo.at(i), ip, &port);
        printf("%16s:%05d|%20s", ip, port, "");
    }

    for (int i = 0; i < (int)jugadoresRegistrados.size(); ) {
        if (jugadoresRegistrados[i].socket == s) {
            estadosAutos.erase(std::to_string(jugadoresRegistrados[i].posicion));
            jugadoresRegistrados.erase(jugadoresRegistrados.begin() + i);
        }
        else {
            i++;
        }
    }
}

void OnClientRecv(SOCKET s, char* buf, int length) {
    std::string response_hdr, response_body;
    std::map<std::string, std::string> rHdr;
    std::string straux;

    char ip[17];
    uint16_t port;

    server1.GetPeerData(s, ip, &port);

    std::string peticionCompleta;

    if (!EsperarPeticionCompleta(
            s,
            buf,
            length,
            peticionCompleta
        )) {
        return;
    }

    gotoxy(1, 4);
    printf("LENGTH: %4d\r\n", (int)peticionCompleta.size());

    server1.SplitRequest(peticionCompleta);
    rHdr = server1.GetRequestHeader();

    printf("HEADER SIZE: %3d\r\n", (int)rHdr.size());
    printf("Method: %-10s\r\n", rHdr["Method:"].c_str());
    straux = rHdr["Endpoint:"];
    if (straux.size() > 20)
        straux = straux.substr(1, 17) + "...";
    printf("Endpoint: %-20s\r\n", straux.c_str());
    straux = rHdr["Content-Type:"];
    if (straux.size() > 20)
        straux = straux.substr(1, 17) + "...";
    printf("Content-Type: %-20s\r\n", straux.c_str());
    printf("Content-Length: %-3s\r\n", rHdr["Content-Length:"].c_str());

    if (server1.GetBody().size()) {
        printf("BODY: %3d\r\n", std::stoi(rHdr["Content-Length:"]));
        clreol();
        std::cout << server1.GetBody();
    }
    else {
        printf("BODY: 000\r\n");
        clreol();
    }

    for (int i = 0; i < (int)clientsInfo.size(); i++) {
        if (clientsInfo.at(i) == s) {
            gotoxy(40, 2 + i);
            straux = rHdr["Endpoint:"];
            if (straux.size() > 20)
                straux = straux.substr(1, 17) + "...";
            printf("%16s:%05d|%20s", ip, port, straux.c_str());
            break;
        }
    }

    if (rHdr["Endpoint:"] == "/") {
        EnviarArchivo(s, "HTMLPage/index.html", "text/html");
    }

    if (rHdr["Endpoint:"] == "/style.css") {
        EnviarArchivo(s, "HTMLPage/style.css", "text/css");
    }

    if (rHdr["Endpoint:"] == "/javacode.js") {
        EnviarArchivo(s, "HTMLPage/javacode.js", "application/javascript");
    }

    if (rHdr["Endpoint:"].find("/pistas/") == 0) {
        std::string ruta = "HTMLPage" + rHdr["Endpoint:"];
        EnviarArchivo(s, ruta, "image/svg+xml");
    }

    if (rHdr["Endpoint:"].find("/autos/") == 0) {
        std::string ruta = "HTMLPage" + rHdr["Endpoint:"];
        EnviarArchivo(s, ruta, "image/png");
    }

    // ==========================================
    // REGISTRO DE JUGADORES (CON NOMBRE)
    // ==========================================
    if (rHdr["Endpoint:"] == "/register-player") {
        if (rHdr["Method:"] == "POST") {
            BodySplitJSON(server1.GetBody());

            if (
                myJSON.find("nombre") == myJSON.end() ||
                myJSON.find("pista") == myJSON.end() ||
                myJSON.find("maxJugadores") == myJSON.end() ||
                myJSON.find("identificador") == myJSON.end()
            ) {
                response_body = "{\"error\":\"Datos incompletos\"}";
                response_hdr = "HTTP/1.1 400 Bad Request\r\n";
            }
            else {
                std::string nombre = myJSON["nombre"];
                std::string identificador = myJSON["identificador"];

                if (nombre.size() >= 2 && nombre.front() == '"') {
                    nombre = nombre.substr(1, nombre.size() - 2);
                }

                if (identificador.size() >= 2 && identificador.front() == '"') {
                    identificador = identificador.substr(1, identificador.size() - 2);
                }

                if (nombre.empty()) {
                    nombre = "Jugador";
                }

                int pista = std::stoi(myJSON["pista"]);
                int maxJugadores = std::stoi(myJSON["maxJugadores"]);

                if (!PistaValida(pista)) {
                    response_body = "{\"error\":\"Pista no valida (solo 1, 2 o 3)\"}";
                    response_hdr = "HTTP/1.1 400 Bad Request\r\n";
                }
                else {
                    char* testBuf = nullptr;
                    size_t testLen = 0;
                    if (!LeerArchivoCompleto(ObtenerRutaPista(pista), testBuf, testLen)) {
                        response_body = "{\"error\":\"Archivo de pista no encontrado\"}";
                        response_hdr = "HTTP/1.1 404 Not Found\r\n";
                    }
                    else {
                        delete[] testBuf;

                        bool yaRegistrado = false;
                        int posicionAsignada = 0;

                        for (auto& jugador : jugadoresRegistrados) {
                            if (jugador.identificador == identificador) {
                                yaRegistrado = true;
                                jugador.nombre = nombre;
                                jugador.pista = pista;
                                jugador.maxJugadores = maxJugadores;
                                jugador.socket = s;
                                posicionAsignada = jugador.posicion;
                                break;
                            }
                        }

                        if (yaRegistrado) {
                            pistaActiva = pista;
                            response_body =
                                "{\"posicion\":" + std::to_string(posicionAsignada) +
                                ",\"nombre\":\"" + EscaparJSON(nombre) + "\"" +
                                ",\"pista\":" + std::to_string(pista) +
                                ",\"vueltasObjetivo\":" + std::to_string(VUELTAS_OBJETIVO) +
                                ",\"meta\":" + std::to_string(ObtenerDistanciaMeta(pista)) +
                                ",\"mensaje\":\"Jugador ya registrado\"}";
                            response_hdr = "HTTP/1.1 200 OK\r\n";
                        }
                        else {
                            std::vector<bool> puestosOcupados(maxJugadores, false);

                            for (const auto& jugador : jugadoresRegistrados) {
                                if (
                                    jugador.pista == pista &&
                                    jugador.maxJugadores == maxJugadores &&
                                    jugador.posicion >= 1 &&
                                    jugador.posicion <= maxJugadores
                                ) {
                                    puestosOcupados[jugador.posicion - 1] = true;
                                }
                            }

                            int posicionLibre = 0;

                            for (int i = 0; i < maxJugadores; i++) {
                                if (!puestosOcupados[i]) {
                                    posicionLibre = i + 1;
                                    break;
                                }
                            }

                            if (posicionLibre == 0) {
                                response_body = "{\"error\":\"Partida completa\"}";
                                response_hdr = "HTTP/1.1 409 Conflict\r\n";
                            }
                            else {
                                JugadorRegistrado nuevoJugador;
                                nuevoJugador.nombre = nombre;
                                nuevoJugador.posicion = posicionLibre;
                                nuevoJugador.pista = pista;
                                nuevoJugador.maxJugadores = maxJugadores;
                                nuevoJugador.identificador = identificador;
                                nuevoJugador.socket = s;

                                jugadoresRegistrados.push_back(nuevoJugador);
                                pistaActiva = pista;

                                response_body =
                                    "{\"posicion\":" + std::to_string(posicionLibre) +
                                    ",\"nombre\":\"" + EscaparJSON(nombre) + "\"" +
                                    ",\"pista\":" + std::to_string(pista) +
                                    ",\"vueltasObjetivo\":" + std::to_string(VUELTAS_OBJETIVO) +
                                    ",\"meta\":" + std::to_string(ObtenerDistanciaMeta(pista)) +
                                    ",\"mensaje\":\"Jugador registrado\"}";
                                response_hdr = "HTTP/1.1 200 OK\r\n";
                            }
                        }
                    }
                }
            }

            response_hdr += "Content-Type: application/json\r\n";
            response_hdr += "Content-Length: " + std::to_string(response_body.size());
            response_hdr += "\r\n\r\n";

            server1.Send(s, (char*)response_hdr.c_str(), response_hdr.size());
            server1.Send(s, (char*)response_body.c_str(), response_body.size());
        }
    }

    // ==========================================
    // ESTADO DE LA PARTIDA
    // ==========================================
    if (rHdr["Endpoint:"] == "/match-status") {
        if (rHdr["Method:"] == "POST") {
            BodySplitJSON(server1.GetBody());

            if (
                myJSON.find("pista") == myJSON.end() ||
                myJSON.find("maxJugadores") == myJSON.end()
            ) {
                response_body = "{\"error\":\"Datos incompletos\"}";
                response_hdr = "HTTP/1.1 400 Bad Request\r\n";
            }
            else {
                int pista = std::stoi(myJSON["pista"]);
                int maxJugadores = std::stoi(myJSON["maxJugadores"]);

                if (!PistaValida(pista)) {
                    response_body = "{\"error\":\"Pista no valida\"}";
                    response_hdr = "HTTP/1.1 400 Bad Request\r\n";
                }
                else {
                    int jugadoresActuales = 0;
                    std::string jugadoresJSON = "[";
                    bool primero = true;

                    for (const auto& jugador : jugadoresRegistrados) {
                        if (
                            jugador.pista == pista &&
                            jugador.maxJugadores == maxJugadores
                        ) {
                            jugadoresActuales++;
                            if (!primero) jugadoresJSON += ",";
                            primero = false;
                            jugadoresJSON +=
                                "{\"id\":" + std::to_string(jugador.posicion) +
                                ",\"nombre\":\"" + EscaparJSON(jugador.nombre) + "\"}";
                        }
                    }
                    jugadoresJSON += "]";

                    bool partidaCompleta = jugadoresActuales >= maxJugadores;

                    if (partidaCompleta) {
                        pistaActiva = pista;
                    }

                    response_body =
                        "{\"jugadores\":" + std::to_string(jugadoresActuales) +
                        ",\"requeridos\":" + std::to_string(maxJugadores) +
                        ",\"pista\":" + std::to_string(pista) +
                        ",\"vueltasObjetivo\":" + std::to_string(VUELTAS_OBJETIVO) +
                        ",\"meta\":" + std::to_string(ObtenerDistanciaMeta(pista)) +
                        ",\"completa\":" + (partidaCompleta ? "true" : "false") +
                        ",\"listaJugadores\":" + jugadoresJSON +
                        "}";

                    response_hdr = "HTTP/1.1 200 OK\r\n";
                }
            }

            response_hdr += "Content-Type: application/json\r\n";
            response_hdr += "Content-Length: " + std::to_string(response_body.size());
            response_hdr += "\r\n\r\n";

            server1.Send(s, (char*)response_hdr.c_str(), response_hdr.size());
            server1.Send(s, (char*)response_body.c_str(), response_body.size());
        }
    }

    // ==========================================
    // CONTROL DE INICIO Y DETENCION (CON CUENTA REGRESIVA)
    // ==========================================
    if (rHdr["Endpoint:"] == "/race-control") {
        if (rHdr["Method:"] == "POST") {
            BodySplitJSON(server1.GetBody());

            if (myJSON.find("accion") == myJSON.end()) {
                response_body = "{\"error\":\"Falta la accion\"}";
                response_hdr = "HTTP/1.1 400 Bad Request\r\n";
            }
            else {
                std::string accion = myJSON["accion"];

                if (accion.size() >= 2 && accion.front() == '"') {
                    accion = accion.substr(1, accion.size() - 2);
                }

                if (myJSON.find("pista") != myJSON.end()) {
                    int p = std::stoi(myJSON["pista"]);
                    if (PistaValida(p)) {
                        pistaActiva = p;
                    }
                }

                if (accion == "iniciar") {
                    carreraIniciada = true;
                    carreraFinalizada = false;
                    ganadorId = 0;
                    ganadorNombre = "";
                    estadosAutos.clear();
                    timestampInicioCarrera =
                        ObtenerTiempoActualMs() + (SEGUNDOS_CUENTA_REGRESIVA * 1000LL);
                }
                else if (accion == "detener") {
                    carreraIniciada = false;
                    timestampInicioCarrera = 0;
                }

                response_body = ConstruirEstadoCarreraJSON();
                response_hdr = "HTTP/1.1 200 OK\r\n";
            }

            response_hdr += "Content-Type: application/json\r\n";
            response_hdr += "Content-Length: " + std::to_string(response_body.size());
            response_hdr += "\r\n\r\n";

            server1.Send(s, (char*)response_hdr.c_str(), response_hdr.size());
            server1.Send(s, (char*)response_body.c_str(), response_body.size());
        }
    }

    // ==========================================
    // CONSULTAR ESTADO DE LA CARRERA
    // ==========================================
    if (rHdr["Endpoint:"] == "/race-status") {
        if (rHdr["Method:"] == "GET") {
            response_body = ConstruirEstadoCarreraJSON();

            response_hdr = "HTTP/1.1 200 OK\r\n";
            response_hdr += "Content-Type: application/json\r\n";
            response_hdr += "Content-Length: " + std::to_string(response_body.size());
            response_hdr += "\r\n\r\n";

            server1.Send(s, (char*)response_hdr.c_str(), response_hdr.size());
            server1.Send(s, (char*)response_body.c_str(), response_body.size());
        }
    }

    // ==========================================
    // SINCRONIZAR POSICIONES, VUELTAS Y GANADOR
    // ==========================================
    if (rHdr["Endpoint:"] == "/race-positions") {
        if (rHdr["Method:"] == "POST") {
            BodySplitJSON(server1.GetBody());

            if (
                myJSON.find("identificador") == myJSON.end() ||
                myJSON.find("x") == myJSON.end() ||
                myJSON.find("y") == myJSON.end() ||
                myJSON.find("angulo") == myJSON.end() ||
                myJSON.find("velocidad") == myJSON.end() ||
                myJSON.find("distancia") == myJSON.end()
            ) {
                response_body = "{\"error\":\"Datos incompletos\"}";
                response_hdr = "HTTP/1.1 400 Bad Request\r\n";
            }
            else {
                std::string identificador = myJSON["identificador"];

                if (identificador.size() >= 2 && identificador.front() == '"') {
                    identificador = identificador.substr(1, identificador.size() - 2);
                }

                bool cruzoMetaCliente = false;
                if (myJSON.find("cruzoMeta") != myJSON.end()) {
                    cruzoMetaCliente = (myJSON["cruzoMeta"] == "true");
                }

                int vueltasCliente = 0;
                if (myJSON.find("vueltas") != myJSON.end()) {
                    vueltasCliente = std::stoi(myJSON["vueltas"]);
                }

                bool jugadorEncontrado = false;

                for (const auto& jugador : jugadoresRegistrados) {
                    if (jugador.identificador == identificador) {
                        EstadoAuto estado;

                        estado.x = std::stod(myJSON["x"]);
                        estado.y = std::stod(myJSON["y"]);
                        estado.angulo = std::stod(myJSON["angulo"]);
                        estado.velocidad = std::stod(myJSON["velocidad"]);
                        estado.distancia = std::stod(myJSON["distancia"]);
                        estado.vueltas = vueltasCliente;
                        estado.pista = jugador.pista;
                        estado.maxJugadores = jugador.maxJugadores;

                        estadosAutos[std::to_string(jugador.posicion)] = estado;

                        if (
                            carreraIniciada &&
                            !carreraFinalizada &&
                            (cruzoMetaCliente || estado.vueltas >= VUELTAS_OBJETIVO)
                        ) {
                            carreraIniciada = false;
                            carreraFinalizada = true;
                            timestampInicioCarrera = 0;
                            ganadorId = jugador.posicion;
                            ganadorNombre = ObtenerEtiquetaJugador(jugador.posicion, jugador.nombre);
                        }

                        jugadorEncontrado = true;
                        break;
                    }
                }

                if (jugadorEncontrado) {
                    response_body =
                        std::string("{\"actualizado\":true") +
                        ",\"finalizada\":" + (carreraFinalizada ? "true" : "false") +
                        ",\"ganadorId\":" + std::to_string(ganadorId) +
                        ",\"ganadorNombre\":\"" + EscaparJSON(ganadorNombre) + "\"}";
                    response_hdr = "HTTP/1.1 200 OK\r\n";
                }
                else {
                    response_body = "{\"error\":\"Jugador no registrado\"}";
                    response_hdr = "HTTP/1.1 404 Not Found\r\n";
                }
            }

            response_hdr += "Content-Type: application/json\r\n";
            response_hdr += "Content-Length: " + std::to_string(response_body.size());
            response_hdr += "\r\n\r\n";

            server1.Send(s, (char*)response_hdr.c_str(), response_hdr.size());
            server1.Send(s, (char*)response_body.c_str(), response_body.size());
        }

        if (rHdr["Method:"] == "GET") {
            response_body = "{\"autos\":[";

            bool primero = true;

            for (const auto& [id, estado] : estadosAutos) {
                if (estado.pista != pistaActiva) {
                    continue;
                }

                if (!primero) {
                    response_body += ",";
                }

                primero = false;

                std::string nombreJugador = "Jugador " + id;
                for (const auto& j : jugadoresRegistrados) {
                    if (std::to_string(j.posicion) == id) {
                        nombreJugador = j.nombre;
                        break;
                    }
                }

                response_body +=
                    "{\"id\":" + id +
                    ",\"nombre\":\"" + EscaparJSON(nombreJugador) + "\"" +
                    ",\"x\":" + std::to_string(estado.x) +
                    ",\"y\":" + std::to_string(estado.y) +
                    ",\"angulo\":" + std::to_string(estado.angulo) +
                    ",\"velocidad\":" + std::to_string(estado.velocidad) +
                    ",\"distancia\":" + std::to_string(estado.distancia) +
                    ",\"vueltas\":" + std::to_string(estado.vueltas) +
                    ",\"pista\":" + std::to_string(estado.pista) +
                    "}";
            }

            response_body +=
                "],\"finalizada\":" + std::string(carreraFinalizada ? "true" : "false") +
                ",\"ganadorId\":" + std::to_string(ganadorId) +
                ",\"ganadorNombre\":\"" + EscaparJSON(ganadorNombre) + "\"}";

            response_hdr = "HTTP/1.1 200 OK\r\n";
            response_hdr += "Content-Type: application/json\r\n";
            response_hdr += "Content-Length: " + std::to_string(response_body.size());
            response_hdr += "\r\n\r\n";

            server1.Send(s, (char*)response_hdr.c_str(), response_hdr.size());
            server1.Send(s, (char*)response_body.c_str(), response_body.size());
        }
    }

    // CANCELAR REGISTRO DE JUGADOR
    if (rHdr["Endpoint:"] == "/cancel-player") {
        if (rHdr["Method:"] == "POST") {
            BodySplitJSON(server1.GetBody());

            if (myJSON.find("identificador") == myJSON.end()) {
                response_body = "{\"error\":\"Falta identificador\"}";
                response_hdr = "HTTP/1.1 400 Bad Request\r\n";
            }
            else {
                std::string identificador = myJSON["identificador"];

                if (identificador.size() >= 2 && identificador.front() == '"') {
                    identificador = identificador.substr(1, identificador.size() - 2);
                }

                bool jugadorEliminado = false;

                for (int i = 0; i < (int)jugadoresRegistrados.size(); i++) {
                    if (jugadoresRegistrados[i].identificador == identificador) {
                        estadosAutos.erase(std::to_string(jugadoresRegistrados[i].posicion));
                        jugadoresRegistrados.erase(jugadoresRegistrados.begin() + i);
                        jugadorEliminado = true;
                        break;
                    }
                }

                response_body =
                    jugadorEliminado
                    ? "{\"cancelado\":true}"
                    : "{\"cancelado\":false}";

                response_hdr = "HTTP/1.1 200 OK\r\n";
            }

            response_hdr += "Content-Type: application/json\r\n";
            response_hdr += "Content-Length: " + std::to_string(response_body.size());
            response_hdr += "\r\n\r\n";

            server1.Send(s, (char*)response_hdr.c_str(), response_hdr.size());
            server1.Send(s, (char*)response_body.c_str(), response_body.size());
        }
    }

    if (rHdr["Endpoint:"] == "/connections") {
        if (rHdr["Method:"] == "GET") {
            response_body = "{\"connections\":" + std::to_string(clientsInfo.size()) + "}";

            response_hdr = "HTTP/1.1 200 OK\r\n";
            response_hdr += "Content-Type: application/json\r\n";
            response_hdr += "Content-Length: " + std::to_string(response_body.size());
            response_hdr += "\r\n\r\n";

            server1.Send(s, (char*)response_hdr.c_str(), response_hdr.size());
            server1.Send(s, (char*)response_body.c_str(), response_body.size());
        }
    }

    if (rHdr["Endpoint:"] == "/count") {
        if (rHdr["Method:"] == "GET") {
            response_body = "{\"cuenta\":" + std::to_string(countNum) + "}";
            response_hdr = "HTTP/1.1 200 ok\r\nContent-Type: application/json\r\n";
            response_hdr = response_hdr + "Content-Length: ";
            response_hdr.append(std::to_string(response_body.size()));
            response_hdr.append("\r\n\r\n");

            server1.Send(s, (char *)response_hdr.c_str(), response_hdr.size());
            server1.Send(s, (char *)response_body.c_str(), response_body.size());

            gotoxy(1, 15);
            printf("BODY LENGTH: %4d", (int)response_body.size());
        }

        if (rHdr["Method:"] == "POST") {
            BodySplitJSON(server1.GetBody());
            gotoxy(1, 20);
            if (myJSON.size()) {
                for (const auto& n : myJSON) {
                    std::cout << n.first << ":" << n.second << ";";
                }
            }

            auto it = myJSON.find("cuenta");
            if (it != myJSON.end()) {
                countNum = std::stoi(myJSON["cuenta"]);
                response_hdr = "HTTP/1.1 200 ok\r\n";
                response_body = "OK";
            }
            else {
                response_hdr = "HTTP/1.1 500 ERROR\r\n";
                response_body = "ERROR";
            }

            response_hdr = response_hdr + "Content-Type: text/plain\r\nContent-Length: ";
            response_hdr = response_hdr + std::to_string(response_body.size());
            response_hdr.append("\r\n\r\n");

            server1.Send(s, (char *)response_hdr.c_str(), response_hdr.size());
            server1.Send(s, (char *)response_body.c_str(), response_body.size());
        }
    }

    if (rHdr["Endpoint:"] == "/increment") {
        countNum++;

        response_body.append("Incremento OK");
        response_hdr = "HTTP/1.1 200 ok\r\nContent-Type: text/plain\r\n";
        response_hdr = response_hdr + "Content-Length: " + std::to_string(response_body.size());
        response_hdr.append("\r\n\r\n");

        server1.Send(s, (char *)response_hdr.c_str(), response_hdr.size());
        server1.Send(s, (char *)response_body.c_str(), response_body.size());

        if (clientsAsync.size()) {
            response_body = "{\"cuenta\":" + std::to_string(countNum) + "}";
            response_hdr = "HTTP/1.1 200 ok\r\nContent-Type: application/json\r\n";
            response_hdr = response_hdr + "Content-Length: ";
            response_hdr.append(std::to_string(response_body.size()));
            response_hdr.append("\r\n\r\n");

            for (int i = 0; i < (int)clientsAsync.size(); i++) {
                server1.Send(clientsAsync.at(i), (char *)response_hdr.c_str(), response_hdr.size());
                server1.Send(clientsAsync.at(i), (char *)response_body.c_str(), response_body.size());
            }
        }
    }

    if (rHdr["Endpoint:"] == "/HOLA") {
        response_body.append("HOLA MUNDO");
        response_hdr = "HTTP/1.1 200 ok\r\nContent-Type: text/plain\r\n";
        response_hdr = response_hdr + "Content-Length: ";
        response_hdr.append(std::to_string(response_body.size()));
        response_hdr.append("\r\n\r\n");
        server1.Send(s, (char *)response_hdr.c_str(), response_hdr.size());
        server1.Send(s, (char *)response_body.c_str(), response_body.size());
    }

    if (rHdr["Endpoint:"] == "/countAsync") {
        int i = 0;
        for (; i < (int)clientsAsync.size(); i++) {
            if (clientsAsync.at(i) == s)
                break;
        }
        if (i == (int)clientsAsync.size())
            clientsAsync.push_back(s);
        gotoxy(40, 1);
        printf("CLIENTS COUNT: %02d - %02d", (int)clientsInfo.size(), (int)clientsAsync.size());
    }

    if (rHdr["Endpoint:"] == "/favicon.ico") {
        std::string fileName = "HTMLPage/favicon.ico";
        char *fileBuf = nullptr;
        size_t length;

        if (LeerArchivoCompleto(fileName, fileBuf, length)) {
            response_hdr = "HTTP/1.1 200 ok\r\nContent-Type: image/x-icon\r\n";
            response_hdr = response_hdr + "Content-Length: ";
            response_hdr.append(std::to_string(length));
            response_hdr.append("\r\n\r\n");
            server1.Send(s, (char *)response_hdr.c_str(), response_hdr.size());

            server1.Send(s, fileBuf, length);

            gotoxy(1, 25);
            clreol();
            std::cout << "Response favicon.ico " << length;

            delete[] fileBuf;
        }
    }
}

int main() {
    int opt;

    setCursorType(100, 0);

    gotoxy(1, 1);
    if (server1.Listen(30000))
        std::cout << "SERVER LISTEN";
    else
        return 0;

    gotoxy(40, 1);
    printf("CLIENTS COUNT: 00");
    gotoxy(1, 3);
    printf("*** REQUEST ***");

    server1.SetOnClientConnected(OnClientConnected);
    server1.SetOnClientDisconnected(OnClientDisconnected);
    server1.SetOnClientRecv(OnClientRecv);

    countNum = 0;

    while (1) {
        opt = 0;
        if (kbhit()) {
            opt = getch();
            if (opt == 0)
                opt = 1000 + getch();
        }

        if (opt == 27)
            break;

        server1.Task();
    }

    server1.Close();
    return 0;
}