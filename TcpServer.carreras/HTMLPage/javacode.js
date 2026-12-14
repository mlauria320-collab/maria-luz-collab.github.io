// - LONG POLLING

let monitorActivo = false;
let abortController = null;

function log(texto) {
    const area = document.getElementById("log");

    if (area) {
        area.textContent =
            "[" + new Date().toLocaleTimeString() + "] "
            + texto + "\n\n" +
            area.textContent;
    }

    console.log(texto);
}

async function leerContador() {
    try {
        log("CLIENTE -> GET /counter");
        const response = await fetch("/counter");
        const data = await response.json();
        log("SERVIDOR -> " + JSON.stringify(data));
        const contador = document.getElementById("contador");
        const valor = document.getElementById("valor");
        if (contador) contador.textContent = data.counter;
        if (valor) valor.value = data.counter;
    } catch (error) {
        console.error(error);
    }
}

async function enviarValor() {
    const campo = document.getElementById("valor");
    if (!campo) return;
    const valor = parseInt(campo.value) || 0;
    try {
        log("CLIENTE -> POST /counter");
        await fetch("/counter", {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ counter: valor })
        });
        const contador = document.getElementById("contador");
        if (contador) contador.textContent = valor;
    } catch (error) {
        console.error(error);
    }
}

function incrementarValor() {
    const campo = document.getElementById("valor");
    if (!campo) return;
    let valor = parseInt(campo.value) || 0;
    valor++;
    campo.value = valor;
    enviarValor();
}

function resetearContador() {
    const campo = document.getElementById("valor");
    const contador = document.getElementById("contador");
    if (campo) campo.value = 0;
    if (contador) contador.textContent = 0;
    log("CLIENTE -> POST /counter/reset");
    fetch("/counter/reset", { method: "POST" });
}

async function esperarContador() {
    if (!monitorActivo) return;
    try {
        abortController = new AbortController();
        log("CLIENTE -> GET /waitcounter");
        const response = await fetch("/waitcounter", { signal: abortController.signal });
        if (!monitorActivo) return;
        const data = await response.json();
        log("LONG POLLING <- " + JSON.stringify(data));
        const contador = document.getElementById("contador");
        const valor = document.getElementById("valor");
        const estado = document.getElementById("estadoEspera");
        if (contador) contador.textContent = data.counter;
        if (valor) valor.value = data.counter;
        if (estado) estado.textContent = "Cambio recibido: " + data.counter;
        esperarContador();
    } catch (error) {
        if (error.name === "AbortError") return;
        console.error(error);
        if (monitorActivo) setTimeout(esperarContador, 1000);
    }
}

function toggleMonitor() {
    monitorActivo = !monitorActivo;
    const estado = document.getElementById("estadoEspera");
    const boton = document.getElementById("btnMonitor");
    if (monitorActivo) {
        if (estado) {
            estado.textContent = "Esperando cambios...";
            estado.className = "activo";
        }
        if (boton) boton.textContent = "Desactivar Long Polling";
        log("LONG POLLING ACTIVADO");
        esperarContador();
    } else {
        if (estado) {
            estado.textContent = "Desactivado";
            estado.className = "inactivo";
        }
        if (boton) boton.textContent = "Activar Long Polling";
        log("LONG POLLING DESACTIVADO");
        if (abortController) abortController.abort();
    }
}

// ==========================================
// CONFIGURACIÓN DE LA PARTIDA
// ==========================================

const VUELTAS_OBJETIVO = 2;

let cantidadJugadores = 2;
let pistaSeleccionada = 1;
let pistaCargadaActualmente = null;
let metaPistaActual = 1600;

const jugadoresRequeridos = document.getElementById("required-players");
const inputNombreJugador = document.getElementById("player-name-input");

const opcionesJugadores = document.querySelectorAll(".player-option");
opcionesJugadores.forEach(opcion => {
    opcion.addEventListener("click", () => {
        cantidadJugadores = Number(opcion.dataset.players);
        if (jugadoresRequeridos) jugadoresRequeridos.textContent = cantidadJugadores;

        opcionesJugadores.forEach(boton => boton.classList.remove("active"));
        opcion.classList.add("active");
        actualizarAutosVisibles();
    });
});

const tarjetasPistas = document.querySelectorAll(".track-card");
tarjetasPistas.forEach(tarjeta => {
    tarjeta.addEventListener("click", () => {
        pistaSeleccionada = Number(tarjeta.dataset.track);

        tarjetasPistas.forEach(card => {
            card.classList.remove("selected");
            const boton = card.querySelector(".track-select");
            if (boton) boton.textContent = "SELECT";
        });

        tarjeta.classList.add("selected");
        const botonSeleccionado = tarjeta.querySelector(".track-select");
        if (botonSeleccionado) botonSeleccionado.textContent = "SELECTED";
    });
});

// ==========================================
// MODAL Y REGISTRO DEL JUGADOR (CON NOMBRE)
// ==========================================

const pantallaPrincipal = document.getElementById("home-screen");
const pantallaCarrera = document.getElementById("game-screen");
const botonContinuar = document.getElementById("btn-continue");

const modalNombre = document.getElementById("name-modal");
const botonCerrarModal = document.getElementById("btn-close-modal");

const colorAsignado = document.getElementById("assigned-color");
const nombreColor = document.getElementById("color-name");
const posicionJugador = document.getElementById("player-position");

const coloresJugadores = {
    1: { nombre: "RED", color: "#e63346" },
    2: { nombre: "YELLOW", color: "#e9ad12" },
    3: { nombre: "BLUE", color: "#0875f5" },
    4: { nombre: "GREEN", color: "#168b58" }
};

let identificador = sessionStorage.getItem("identificadorJugador");
let idJugadorLocal = null;
let nombreJugadorLocal = sessionStorage.getItem("nombreJugador") || "";

if (inputNombreJugador && nombreJugadorLocal) {
    inputNombreJugador.value = nombreJugadorLocal;
}

if (!identificador) {
    identificador = crypto.randomUUID
        ? crypto.randomUUID()
        : "jugador-" + Date.now() + "-" + Math.random().toString(36).substring(2, 10);
    sessionStorage.setItem("identificadorJugador", identificador);
}

let intervaloEstadoPartida = null;
let intervaloTemporizador = null;
let tiempoRestante = 60;
let esperaFinalizada = false;

function actualizarTemporizador() {
    const minutos = Math.floor(tiempoRestante / 60);
    const segundos = tiempoRestante % 60;
    const countdownEl = document.getElementById("waiting-countdown");
    if (countdownEl) {
        countdownEl.textContent =
            String(minutos).padStart(2, "0") + ":" +
            String(segundos).padStart(2, "0");
    }
}

function iniciarTemporizador() {
    tiempoRestante = 60;
    esperaFinalizada = false;
    actualizarTemporizador();

    if (intervaloTemporizador) clearInterval(intervaloTemporizador);

    intervaloTemporizador = setInterval(async () => {
        tiempoRestante--;
        actualizarTemporizador();
        if (tiempoRestante <= 0) {
            clearInterval(intervaloTemporizador);
            intervaloTemporizador = null;
            await cancelarRegistroPorTiempo();
        }
    }, 1000);
}

async function cancelarRegistroPorTiempo() {
    if (esperaFinalizada) return;
    esperaFinalizada = true;

    if (intervaloEstadoPartida) {
        clearInterval(intervaloEstadoPartida);
        intervaloEstadoPartida = null;
    }

    try {
        await fetch("/cancel-player", {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ identificador: identificador })
        });

        const waitingMsg = document.getElementById("waiting-message");
        const connectedEl = document.getElementById("connected-players");
        if (waitingMsg) waitingMsg.textContent = "TIEMPO AGOTADO. La partida fue cancelada.";
        if (connectedEl) connectedEl.textContent = "0";
        if (nombreColor) nombreColor.textContent = "CANCELLED";
        if (posicionJugador) posicionJugador.textContent = "REGISTRO CANCELADO";
    } catch (error) {
        console.error("Error al cancelar el registro:", error);
    }
}

function aplicarNombresJugadores(listaJugadores) {
    if (!Array.isArray(listaJugadores)) return;
    listaJugadores.forEach(item => {
        const jug = jugadores.find(j => j.id === item.id);
        if (jug && item.nombre) {
            jug.nombre = item.nombre;
        }
        const spanNombre = document.getElementById(`name-player-${item.id}`);
        if (spanNombre && item.nombre) {
            spanNombre.textContent = item.nombre;
        }
    });
}

async function actualizarEstadoPartida() {
    try {
        const respuesta = await fetch("/match-status", {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({
                pista: pistaSeleccionada,
                maxJugadores: cantidadJugadores
            })
        });

        const resultado = await respuesta.json();
        if (!respuesta.ok) {
            throw new Error(resultado.error || "Error al consultar la partida.");
        }

        const connectedEl = document.getElementById("connected-players");
        const requiredEl = document.getElementById("required-players");
        if (connectedEl) connectedEl.textContent = resultado.jugadores;
        if (requiredEl) requiredEl.textContent = resultado.requeridos;
        if (resultado.meta) metaPistaActual = Number(resultado.meta);

        aplicarNombresJugadores(resultado.listaJugadores);

        if (resultado.completa && !esperaFinalizada) {
            esperaFinalizada = true;

            if (intervaloTemporizador) {
                clearInterval(intervaloTemporizador);
                intervaloTemporizador = null;
            }
            if (intervaloEstadoPartida) {
                clearInterval(intervaloEstadoPartida);
                intervaloEstadoPartida = null;
            }

            const waitingMsg = document.getElementById("waiting-message");
            if (waitingMsg) waitingMsg.textContent = "¡TODOS LOS JUGADORES ESTÁN LISTOS!";

            if (modalNombre) modalNombre.style.display = "none";
            if (pantallaPrincipal) pantallaPrincipal.style.display = "none";
            if (pantallaCarrera) pantallaCarrera.style.display = "flex";

            await cargarPista(pistaSeleccionada);
        }
    } catch (error) {
        console.error("Error al consultar jugadores:", error);
    }
}

if (botonContinuar) {
    botonContinuar.addEventListener("click", async () => {
        const nombreEscrito = inputNombreJugador
            ? inputNombreJugador.value.trim()
            : "";

        nombreJugadorLocal = nombreEscrito || "Jugador";
        sessionStorage.setItem("nombreJugador", nombreJugadorLocal);

        if (modalNombre) modalNombre.style.display = "flex";
        if (nombreColor) nombreColor.textContent = "ASIGNANDO...";
        if (posicionJugador) posicionJugador.textContent = "PLAYER —";

        try {
            const respuesta = await fetch("/register-player", {
                method: "POST",
                headers: { "Content-Type": "application/json" },
                body: JSON.stringify({
                    nombre: nombreJugadorLocal,
                    pista: pistaSeleccionada,
                    maxJugadores: cantidadJugadores,
                    identificador: identificador
                })
            });

            const resultado = await respuesta.json();
            if (!respuesta.ok) {
                throw new Error(resultado.error || "No se pudo registrar el jugador.");
            }

            const jugadorColor = coloresJugadores[resultado.posicion];
            idJugadorLocal = resultado.posicion;
            if (resultado.meta) metaPistaActual = Number(resultado.meta);

            if (!jugadorColor) {
                throw new Error("El servidor devolvió una posición inválida.");
            }

            const jugLocalObj = jugadores.find(j => j.id === idJugadorLocal);
            if (jugLocalObj) jugLocalObj.nombre = nombreJugadorLocal;

            const spanLocal = document.getElementById(`name-player-${idJugadorLocal}`);
            if (spanLocal) spanLocal.textContent = nombreJugadorLocal;

            if (nombreColor) nombreColor.textContent = jugadorColor.nombre;
            if (colorAsignado) colorAsignado.style.backgroundColor = jugadorColor.color;
            if (posicionJugador) {
                posicionJugador.textContent =
                    `${nombreJugadorLocal} · PLAYER ${resultado.posicion} (${jugadorColor.nombre})`;
            }

            await actualizarEstadoPartida();

            if (intervaloEstadoPartida) clearInterval(intervaloEstadoPartida);
            intervaloEstadoPartida = setInterval(actualizarEstadoPartida, 1000);
            iniciarTemporizador();
        } catch (error) {
            console.error("Error al registrar jugador:", error);
            if (nombreColor) nombreColor.textContent = "ERROR";
            if (posicionJugador) posicionJugador.textContent = error.message;
        }
    });
}

if (botonCerrarModal) {
    botonCerrarModal.addEventListener("click", () => {
        if (modalNombre) modalNombre.style.display = "none";
        if (intervaloEstadoPartida) {
            clearInterval(intervaloEstadoPartida);
            intervaloEstadoPartida = null;
        }
    });
}

// ==========================================
// PISTAS 1, 2 Y 3 + MAPA DE COLISIÓN (NO IRSE AL PASTO)
// ==========================================

const botonStart = document.getElementById("btn-start");
const contenedorPista = document.querySelector(".track-container");
let svgPista = document.querySelector(".race-track");

let canvasColision = null;
let ctxColision = null;
let canvasListo = false;

const configuracionPistas = {
    1: {
        metaDistancia: 1600,
        salidas: [
            { x: 405, y: 390, angulo: 180 },
            { x: 405, y: 430, angulo: 180 },
            { x: 470, y: 390, angulo: 180 },
            { x: 470, y: 430, angulo: 180 }
        ],
        checkpointSvg: { x: 220, y: 120 }
    },
    2: {
        metaDistancia: 1800,
        salidas: [
            { x: 405, y: 390, angulo: 180 },
            { x: 405, y: 430, angulo: 180 },
            { x: 470, y: 390, angulo: 180 },
            { x: 470, y: 430, angulo: 180 }
        ],
        checkpointSvg: { x: 240, y: 120 }
    },
    3: {
        metaDistancia: 2000,
        salidas: [
            { x: 405, y: 390, angulo: 180 },
            { x: 405, y: 430, angulo: 180 },
            { x: 470, y: 390, angulo: 180 },
            { x: 470, y: 430, angulo: 180 }
        ],
        checkpointSvg: { x: 250, y: 120 }
    }
};

function construirMapaColisionDesdeSVG() {
    canvasListo = false;
    if (!svgPista || !contenedorPista) return;

    const rect = contenedorPista.getBoundingClientRect();
    const ancho = Math.max(1, Math.round(rect.width));
    const alto = Math.max(1, Math.round(rect.height));

    if (!canvasColision) {
        canvasColision = document.createElement("canvas");
        ctxColision = canvasColision.getContext("2d", { willReadFrequently: true });
    }

    canvasColision.width = ancho;
    canvasColision.height = alto;
    if (!ctxColision) return;

    const serializado = new XMLSerializer().serializeToString(svgPista);
    const svgBlob = new Blob([serializado], { type: "image/svg+xml;charset=utf-8" });
    const url = URL.createObjectURL(svgBlob);
    const img = new Image();

    img.onload = () => {
        ctxColision.clearRect(0, 0, ancho, alto);
        ctxColision.drawImage(img, 0, 0, ancho, alto);
        canvasListo = true;
        URL.revokeObjectURL(url);
    };

    img.onerror = () => {
        URL.revokeObjectURL(url);
    };

    img.src = url;
}

window.addEventListener("resize", () => {
    if (pantallaCarrera && pantallaCarrera.style.display === "flex") {
        construirMapaColisionDesdeSVG();
        establecerPosicionesIniciales();
    }
});

async function cargarPista(numeroPista) {
    try {
        const pistaNum = [1, 2, 3].includes(Number(numeroPista))
            ? Number(numeroPista)
            : 1;

        const respuesta = await fetch(`./pistas/pista${pistaNum}.svg`, {
            cache: "no-store"
        });

        if (!respuesta.ok) {
            throw new Error(`No se pudo cargar la pista ${pistaNum}`);
        }

        const contenidoSVG = await respuesta.text();
        const parser = new DOMParser();
        const documentoSVG = parser.parseFromString(contenidoSVG, "image/svg+xml");
        const nuevaPista = document.importNode(documentoSVG.documentElement, true);

        nuevaPista.classList.add("race-track");

        const pistaAnterior = contenedorPista ? contenedorPista.querySelector(".race-track") : null;
        if (pistaAnterior) pistaAnterior.remove();

        if (contenedorPista) {
            contenedorPista.insertBefore(nuevaPista, contenedorPista.firstChild);
        }

        svgPista = nuevaPista;
        pistaCargadaActualmente = pistaNum;
        pistaSeleccionada = pistaNum;

        const cfg = configuracionPistas[pistaNum] || configuracionPistas[1];
        metaPistaActual = cfg.metaDistancia;

        jugadores.forEach((jugador, idx) => {
            const salida = cfg.salidas[idx] || cfg.salidas[0];
            jugador.inicioX = salida.x;
            jugador.inicioY = salida.y;
            jugador.anguloInicial = salida.angulo;
        });

        actualizarAutosVisibles();
        establecerPosicionesIniciales();
        construirMapaColisionDesdeSVG();
    } catch (error) {
        console.error("Error al cargar la pista:", error);
    }
}

const jugadores = [
    {
        id: 1,
        nombre: "Jugador rojo",
        color: "#e63346",
        auto: document.getElementById("car-player-1"),
        izquierda: "arrowleft",
        derecha: "arrowright",
        acelerar: "arrowup",
        inicioX: 405,
        inicioY: 390,
        anguloInicial: 180,
        x: 0,
        y: 0,
        angulo: 180,
        velocidad: 75,
        distancia: 0,
        vueltas: 0,
        pasoCheckpoint: false
    },
    {
        id: 2,
        nombre: "Jugador amarillo",
        color: "#e9ad12",
        auto: document.getElementById("car-player-2"),
        izquierda: "arrowleft",
        derecha: "arrowright",
        acelerar: "arrowup",
        inicioX: 405,
        inicioY: 430,
        anguloInicial: 180,
        x: 0,
        y: 0,
        angulo: 180,
        velocidad: 75,
        distancia: 0,
        vueltas: 0,
        pasoCheckpoint: false
    },
    {
        id: 3,
        nombre: "Jugador azul",
        color: "#0875f5",
        auto: document.getElementById("car-player-3"),
        izquierda: "arrowleft",
        derecha: "arrowright",
        acelerar: "arrowup",
        inicioX: 470,
        inicioY: 390,
        anguloInicial: 180,
        x: 0,
        y: 0,
        angulo: 180,
        velocidad: 75,
        distancia: 0,
        vueltas: 0,
        pasoCheckpoint: false
    },
    {
        id: 4,
        nombre: "Jugador verde",
        color: "#168b58",
        auto: document.getElementById("car-player-4"),
        izquierda: "arrowleft",
        derecha: "arrowright",
        acelerar: "arrowup",
        inicioX: 470,
        inicioY: 430,
        anguloInicial: 180,
        x: 0,
        y: 0,
        angulo: 180,
        velocidad: 75,
        distancia: 0,
        vueltas: 0,
        pasoCheckpoint: false
    }
];

function actualizarAutosVisibles() {
    jugadores.forEach(jugador => {
        if (jugador.auto) {
            jugador.auto.style.display =
                jugador.id <= cantidadJugadores ? "block" : "none";
        }
    });
}
actualizarAutosVisibles();

// ==========================================
// CUENTA REGRESIVA DE LARGADA
// ==========================================

function actualizarCuentaRegresiva(restanteMs) {
    const overlay = document.getElementById("countdown-overlay");
    const numeroEl = document.getElementById("countdown-number");
    if (!overlay || !numeroEl) return false;

    if (restanteMs > 0) {
        const segundos = Math.max(1, Math.ceil(restanteMs / 1000));
        numeroEl.textContent = String(segundos);
        overlay.style.position = "absolute";
        overlay.style.inset = "0";
        overlay.style.display = "flex";
        overlay.style.alignItems = "center";
        overlay.style.justifyContent = "center";
        overlay.style.backgroundColor = "rgba(10, 14, 24, 0.45)";
        overlay.style.zIndex = "40";
        numeroEl.style.fontSize = "84px";
        numeroEl.style.fontWeight = "900";
        numeroEl.style.color = "#ffffff";
        numeroEl.style.textShadow = "0 6px 24px rgba(0, 0, 0, 0.85)";
        return true;
    }

    overlay.style.display = "none";
    return false;
}

function ocultarCuentaRegresiva() {
    const overlay = document.getElementById("countdown-overlay");
    if (overlay) overlay.style.display = "none";
}

// ==========================================
// CARTEL DEL GANADOR EN TIEMPO REAL
// ==========================================

function crearOMostrarCartelGanador(ganadorInfo) {
    const modal = document.getElementById("winner-modal");
    const card = document.getElementById("winner-card");
    const badge = document.getElementById("winner-badge");
    const title = document.getElementById("winner-title");
    const subtitle = document.getElementById("winner-subtitle");
    const trackLabel = document.getElementById("winner-track-label");
    const btnCerrar = document.getElementById("btn-close-winner-modal");

    if (!modal || !card || !title || !subtitle) return;

    const jugadorGanador = jugadores.find(j => j.id === ganadorInfo.id) || jugadores[0];
    const colorHex = jugadorGanador ? jugadorGanador.color : "#e9ad12";
    const nombreGanador = ganadorInfo.nombre || (jugadorGanador ? jugadorGanador.nombre : "Ganador");
    const esGanadorLocal = idJugadorLocal !== null && ganadorInfo.id === idJugadorLocal;

    if (trackLabel) {
        trackLabel.textContent = `2 VUELTAS COMPLETADAS · PISTA ${pistaCargadaActualmente || pistaSeleccionada}`;
    }

    if (badge) {
        badge.textContent = `AUTO #${ganadorInfo.id || 1}`;
        badge.style.backgroundColor = colorHex;
        badge.style.color = "#ffffff";
        badge.style.padding = "4px 12px";
        badge.style.borderRadius = "999px";
        badge.style.display = "inline-block";
        badge.style.fontWeight = "bold";
    }

    title.textContent = `¡GANADOR: ${nombreGanador}!`;
    title.style.color = colorHex;

    subtitle.textContent = esGanadorLocal
        ? "¡Felicitaciones! Completaste las 2 vueltas y cruzaste la meta en primer lugar."
        : `${nombreGanador} completó las 2 vueltas y cruzó la meta primero.`;

    card.style.border = `3px solid ${colorHex}`;
    card.style.backgroundColor = "#161b26";
    card.style.color = "#ffffff";
    card.style.padding = "28px 36px";
    card.style.borderRadius = "16px";
    card.style.textAlign = "center";
    card.style.maxWidth = "460px";
    card.style.width = "90%";
    card.style.boxShadow = "0 18px 45px rgba(0, 0, 0, 0.65)";

    if (btnCerrar) {
        btnCerrar.style.backgroundColor = colorHex;
        btnCerrar.style.color = "#ffffff";
        btnCerrar.style.border = "none";
        btnCerrar.style.padding = "10px 24px";
        btnCerrar.style.borderRadius = "8px";
        btnCerrar.style.fontWeight = "bold";
        btnCerrar.style.cursor = "pointer";
        btnCerrar.style.marginTop = "14px";
        btnCerrar.onclick = () => ocultarCartelGanador();
    }

    modal.style.position = "absolute";
    modal.style.inset = "0";
    modal.style.display = "flex";
    modal.style.alignItems = "center";
    modal.style.justifyContent = "center";
    modal.style.backgroundColor = "rgba(10, 14, 24, 0.78)";
    modal.style.zIndex = "50";
}

function ocultarCartelGanador() {
    const modal = document.getElementById("winner-modal");
    if (modal) modal.style.display = "none";
}

// ==========================================
// MOVIMIENTO, DETECCIÓN DE PASTO Y 2 VUELTAS
// ==========================================

const VELOCIDAD_INICIAL = 75;
const ACELERACION = 100;
const DESACELERACION = 100;
const VELOCIDAD_GIRO = 180;

let carreraIniciada = false;
let bloqueadoPorCuentaRegresiva = false;
let animacionId = null;
let ultimoTiempo = 0;
let metaAlcanzadaLocal = false;

let ordenLlegada = [];
const teclasPresionadas = new Set();

function convertirCoordenadas(x, y) {
    if (!svgPista || !svgPista.createSVGPoint || !contenedorPista) {
        return { x, y };
    }

    const punto = svgPista.createSVGPoint();
    punto.x = x;
    punto.y = y;

    const matriz = svgPista.getScreenCTM();
    if (!matriz) return { x, y };

    const puntoPantalla = punto.matrixTransform(matriz);
    const rect = contenedorPista.getBoundingClientRect();

    return {
        x: puntoPantalla.x - rect.left,
        y: puntoPantalla.y - rect.top
    };
}

function esPixelPasto(r, g, b, a) {
    if (a < 20) return false;
    return (g > r + 14 && g > b + 8);
}

function estaDentroDeLaPista(candidatoX, candidatoY) {
    if (!contenedorPista) return true;

    const rect = contenedorPista.getBoundingClientRect();
    const margen = 14;

    if (
        candidatoX < margen ||
        candidatoX > rect.width - margen ||
        candidatoY < margen ||
        candidatoY > rect.height - margen
    ) {
        return false;
    }

    if (canvasListo && ctxColision && canvasColision.width > 0 && canvasColision.height > 0) {
        const sx = Math.round((candidatoX / rect.width) * canvasColision.width);
        const sy = Math.round((candidatoY / rect.height) * canvasColision.height);

        const puntosMuestra = [
            [sx, sy],
            [sx + 6, sy],
            [sx - 6, sy],
            [sx, sy + 6],
            [sx, sy - 6]
        ];

        for (const [mx, my] of puntosMuestra) {
            if (mx < 0 || my < 0 || mx >= canvasColision.width || my >= canvasColision.height) {
                return false;
            }
            const pixel = ctxColision.getImageData(mx, my, 1, 1).data;
            if (esPixelPasto(pixel[0], pixel[1], pixel[2], pixel[3])) {
                return false;
            }
        }
    }

    return true;
}

function actualizarVueltasYMeta(jugador) {
    if (jugador.vueltas >= VUELTAS_OBJETIVO) {
        jugador.vueltas = VUELTAS_OBJETIVO;
        return true;
    }

    const cfg = configuracionPistas[pistaCargadaActualmente || pistaSeleccionada] || configuracionPistas[1];
    const cpPantalla = convertirCoordenadas(cfg.checkpointSvg.x, cfg.checkpointSvg.y);
    const metaPantalla = convertirCoordenadas(jugador.inicioX, jugador.inicioY);

    const distanciaPorVuelta = metaPistaActual / VUELTAS_OBJETIVO;
    const distanciaEnVueltaActual = jugador.distancia - (jugador.vueltas * distanciaPorVuelta);

    // 1. Marcar checkpoint tras recorrer al menos 30% de la vuelta actual
    const distCheckpoint = Math.hypot(jugador.x - cpPantalla.x, jugador.y - cpPantalla.y);
    if (!jugador.pasoCheckpoint && distanciaEnVueltaActual >= distanciaPorVuelta * 0.30 && distCheckpoint < 95) {
        jugador.pasoCheckpoint = true;
    }

    // 2. Sumar vuelta únicamente tras pasar el checkpoint, recorrer >= 70% de la vuelta y volver a la meta
    const distMeta = Math.hypot(jugador.x - metaPantalla.x, jugador.y - metaPantalla.y);
    if (
        jugador.pasoCheckpoint &&
        distanciaEnVueltaActual >= distanciaPorVuelta * 0.70 &&
        distMeta < 42
    ) {
        jugador.vueltas = Math.min(VUELTAS_OBJETIVO, jugador.vueltas + 1);
        jugador.pasoCheckpoint = false;
        log(`${jugador.nombre} completó la vuelta ${jugador.vueltas}/${VUELTAS_OBJETIVO}`);

        if (jugador.vueltas >= VUELTAS_OBJETIVO) {
            return true;
        }
    }

    return false;
}

function establecerPosicionesIniciales() {
    jugadores.forEach(jugador => {
        const posicion = convertirCoordenadas(jugador.inicioX, jugador.inicioY);
        jugador.x = posicion.x;
        jugador.y = posicion.y;
        jugador.angulo = jugador.anguloInicial || 180;
        jugador.velocidad = VELOCIDAD_INICIAL;
        jugador.distancia = 0;
        jugador.vueltas = 0;
        jugador.pasoCheckpoint = false;
        dibujarAuto(jugador);
    });
}

function dibujarAuto(jugador) {
    if (!jugador.auto) return;
    jugador.auto.style.left = jugador.x + "px";
    jugador.auto.style.top = jugador.y + "px";
    jugador.auto.style.transform = `translate(-50%, -50%) rotate(${jugador.angulo}deg)`;
}

let sincronizacionOcupada = false;

async function sincronizarPosiciones(forzarInmediato = false) {
    if (!carreraIniciada || idJugadorLocal === null || !contenedorPista) return;
    if (sincronizacionOcupada && !forzarInmediato) return;

    sincronizacionOcupada = true;

    try {
        const jugadorLocal = jugadores.find(j => j.id === idJugadorLocal);
        if (!jugadorLocal) return;

        const vueltasClavadas = Math.min(VUELTAS_OBJETIVO, jugadorLocal.vueltas);
        jugadorLocal.vueltas = vueltasClavadas;

        const rect = contenedorPista.getBoundingClientRect();
        const ancho = rect.width || 1;
        const alto = rect.height || 1;
        const cruzo = metaAlcanzadaLocal || vueltasClavadas >= VUELTAS_OBJETIVO;

        const resPost = await fetch("/race-positions", {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({
                identificador: identificador,
                x: jugadorLocal.x / ancho,
                y: jugadorLocal.y / alto,
                angulo: jugadorLocal.angulo,
                velocidad: jugadorLocal.velocidad,
                distancia: jugadorLocal.distancia,
                vueltas: vueltasClavadas,
                cruzoMeta: cruzo
            })
        });

        if (resPost.ok) {
            const infoPost = await resPost.json();
            if (infoPost.finalizada) {
                ultimoEstadoServidor = false;
                detenerCarrera({
                    id: infoPost.ganadorId,
                    nombre: infoPost.ganadorNombre
                });
                return;
            }
        }

        const respuesta = await fetch("/race-positions", { cache: "no-store" });
        if (!respuesta.ok) throw new Error("No se pudieron recibir las posiciones.");

        const datos = await respuesta.json();

        datos.autos.forEach(autoServidor => {
            const jugador = jugadores.find(j => j.id === autoServidor.id);
            if (!jugador) return;

            if (autoServidor.nombre) {
                jugador.nombre = autoServidor.nombre;
                const spanN = document.getElementById(`name-player-${jugador.id}`);
                if (spanN) spanN.textContent = autoServidor.nombre;
            }

            if (typeof autoServidor.vueltas === "number") {
                jugador.vueltas = Math.min(
                    VUELTAS_OBJETIVO,
                    Math.max(jugador.vueltas, autoServidor.vueltas)
                );
            }

            if (jugador.id !== idJugadorLocal) {
                jugador.x = autoServidor.x * ancho;
                jugador.y = autoServidor.y * alto;
                jugador.angulo = autoServidor.angulo;
                jugador.velocidad = autoServidor.velocidad;
                jugador.distancia = autoServidor.distancia;
                dibujarAuto(jugador);
            }
        });

        actualizarPosiciones();

        if (datos.finalizada) {
            ultimoEstadoServidor = false;
            detenerCarrera({
                id: datos.ganadorId,
                nombre: datos.ganadorNombre
            });
        }
    } catch (error) {
        console.error("Error al sincronizar posiciones:", error);
    } finally {
        sincronizacionOcupada = false;
    }
}

function actualizarPosiciones() {
    const activos = jugadores.slice(0, cantidadJugadores);
    const clasificacion = [...activos].sort((a, b) => {
        if (b.vueltas !== a.vueltas) return b.vueltas - a.vueltas;
        return b.distancia - a.distancia;
    });

    clasificacion.forEach((jugador, indice) => {
        const rankEl = document.getElementById(`rank${jugador.id}`);
        if (rankEl) {
            rankEl.textContent = carreraIniciada ? `#${indice + 1}` : "#0";
        }
        const lapsEl = document.getElementById(`laps${jugador.id}`);
        if (lapsEl) {
            const vueltasMostradas = Math.min(VUELTAS_OBJETIVO, Math.max(0, jugador.vueltas));
            lapsEl.textContent = `Vuelta ${vueltasMostradas}/${VUELTAS_OBJETIVO}`;
        }
    });
}

function moverAutos(tiempo) {
    if (!carreraIniciada) return;

    if (!ultimoTiempo) ultimoTiempo = tiempo;
    const delta = Math.min((tiempo - ultimoTiempo) / 1000, 0.05);
    ultimoTiempo = tiempo;

    if (!bloqueadoPorCuentaRegresiva && !metaAlcanzadaLocal) {
        jugadores.forEach(jugador => {
            if (jugador.id !== idJugadorLocal) return;

            if (teclasPresionadas.has(jugador.izquierda)) {
                jugador.angulo -= VELOCIDAD_GIRO * delta;
            }
            if (teclasPresionadas.has(jugador.derecha)) {
                jugador.angulo += VELOCIDAD_GIRO * delta;
            }
            if (teclasPresionadas.has(jugador.acelerar)) {
                jugador.velocidad += ACELERACION * delta;
            } else {
                jugador.velocidad = Math.max(
                    VELOCIDAD_INICIAL,
                    jugador.velocidad - DESACELERACION * delta
                );
            }

            const radianes = jugador.angulo * Math.PI / 180;
            const pasoX = Math.cos(radianes) * jugador.velocidad * delta;
            const pasoY = Math.sin(radianes) * jugador.velocidad * delta;

            const candidatoX = jugador.x + pasoX;
            const candidatoY = jugador.y + pasoY;

            if (estaDentroDeLaPista(candidatoX, candidatoY)) {
                jugador.x = candidatoX;
                jugador.y = candidatoY;
                jugador.distancia += Math.hypot(pasoX, pasoY);
            } else {
                jugador.velocidad = VELOCIDAD_INICIAL * 0.45;
            }

            dibujarAuto(jugador);

            const completoDosVueltas = actualizarVueltasYMeta(jugador);
            if (!metaAlcanzadaLocal && completoDosVueltas) {
                metaAlcanzadaLocal = true;
                jugador.vueltas = VUELTAS_OBJETIVO;
                jugador.velocidad = 0;
                actualizarPosiciones();
                sincronizarPosiciones(true);
            }
        });
    }

    actualizarPosiciones();
    animacionId = requestAnimationFrame(moverAutos);
}

document.addEventListener("keydown", function(evento) {
    const tag = evento.target && evento.target.tagName ? evento.target.tagName.toLowerCase() : "";
    if (tag === "input" || tag === "textarea") return;

    const tecla = evento.key.toLowerCase();
    if (["arrowup", "arrowleft", "arrowright"].includes(tecla)) {
        evento.preventDefault();
    }
    teclasPresionadas.add(tecla);
});

document.addEventListener("keyup", function(evento) {
    teclasPresionadas.delete(evento.key.toLowerCase());
});

window.addEventListener("blur", function() {
    teclasPresionadas.clear();
});

async function iniciarCarrera(pistaServidor = null, cuentaRestanteMs = 0) {
    if (carreraIniciada) return;

    ocultarCartelGanador();

    const pistaAUsar = pistaServidor || pistaSeleccionada;
    if (pistaCargadaActualmente !== pistaAUsar) {
        await cargarPista(pistaAUsar);
    } else if (!canvasListo) {
        construirMapaColisionDesdeSVG();
    }

    carreraIniciada = true;
    metaAlcanzadaLocal = false;
    bloqueadoPorCuentaRegresiva = actualizarCuentaRegresiva(cuentaRestanteMs);

    ordenLlegada = [];
    ultimoTiempo = 0;
    teclasPresionadas.clear();

    jugadores.forEach(jugador => {
        jugador.distancia = 0;
        jugador.velocidad = VELOCIDAD_INICIAL;
        jugador.vueltas = 0;
        jugador.pasoCheckpoint = false;
    });

    establecerPosicionesIniciales();

    const listaResultados = document.getElementById("last-results-list");
    if (listaResultados) listaResultados.innerHTML = "";

    if (botonStart) {
        botonStart.textContent = "DETENER";
        botonStart.disabled = false;
    }

    actualizarPosiciones();
    log("¡Carrera iniciada en la pista " + pistaAUsar + "!");
    animacionId = requestAnimationFrame(moverAutos);
}

function detenerCarrera(ganadorServidor = null) {
    if (!carreraIniciada && !ganadorServidor) return;

    const estabaIniciada = carreraIniciada;
    carreraIniciada = false;
    bloqueadoPorCuentaRegresiva = false;
    ocultarCuentaRegresiva();

    if (animacionId) {
        cancelAnimationFrame(animacionId);
        animacionId = null;
    }

    teclasPresionadas.clear();

    const activos = jugadores.slice(0, cantidadJugadores);
    ordenLlegada = [...activos].sort((a, b) => {
        if (b.vueltas !== a.vueltas) return b.vueltas - a.vueltas;
        return b.distancia - a.distancia;
    });

    if (ganadorServidor && ganadorServidor.id) {
        const idxGanador = ordenLlegada.findIndex(j => j.id === ganadorServidor.id);
        if (idxGanador > 0) {
            const [ganadorObj] = ordenLlegada.splice(idxGanador, 1);
            ordenLlegada.unshift(ganadorObj);
        }
    }

    const lista = document.getElementById("last-results-list");
    if (lista && (estabaIniciada || ganadorServidor)) {
        lista.innerHTML = "";

        ordenLlegada.forEach((jugador, indice) => {
            const elemento = document.createElement("li");
            elemento.className = "result-item";

            const circulo = document.createElement("span");
            circulo.className = "result-color player-color";
            circulo.style.backgroundColor = jugador.color;

            const texto = document.createElement("span");
            texto.textContent =
                `${indice + 1}° - ${jugador.nombre}` +
                (indice === 0 && ganadorServidor ? " 🏆" : "");

            elemento.appendChild(circulo);
            elemento.appendChild(texto);
            lista.appendChild(elemento);
        });
    }

    if (ganadorServidor && ganadorServidor.id) {
        crearOMostrarCartelGanador(ganadorServidor);
        log("Carrera finalizada. Ganador: " + ganadorServidor.nombre);
    } else if (estabaIniciada) {
        log("Carrera detenida.");
    }

    establecerPosicionesIniciales();
    actualizarPosiciones();

    if (botonStart) botonStart.textContent = "START";
}

let ultimoEstadoServidor = false;

async function consultarEstadoCarrera() {
    try {
        const respuesta = await fetch("/race-status", { cache: "no-store" });
        if (!respuesta.ok) return;

        const datos = await respuesta.json();

        if (datos.meta) metaPistaActual = Number(datos.meta);

        if (datos.pista && pistaCargadaActualmente !== datos.pista && pantallaCarrera && pantallaCarrera.style.display === "flex") {
            await cargarPista(datos.pista);
        }

        if (datos.iniciada) {
            bloqueadoPorCuentaRegresiva = actualizarCuentaRegresiva(datos.cuentaRestanteMs || 0);
        } else {
            bloqueadoPorCuentaRegresiva = false;
            ocultarCuentaRegresiva();
        }

        if (datos.iniciada !== ultimoEstadoServidor) {
            ultimoEstadoServidor = datos.iniciada;

            if (datos.iniciada) {
                await iniciarCarrera(datos.pista, datos.cuentaRestanteMs || 0);
            } else {
                const ganadorInfo = datos.finalizada && datos.ganadorId
                    ? { id: datos.ganadorId, nombre: datos.ganadorNombre }
                    : null;
                detenerCarrera(ganadorInfo);
            }
        } else if (!datos.iniciada && datos.finalizada && datos.ganadorId && carreraIniciada) {
            ultimoEstadoServidor = false;
            detenerCarrera({
                id: datos.ganadorId,
                nombre: datos.ganadorNombre
            });
        }
    } catch (error) {
        console.error("Error al consultar estado de carrera:", error);
    }
}

async function enviarOrdenCarrera(accion) {
    try {
        const respuesta = await fetch("/race-control", {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({
                accion: accion,
                pista: pistaSeleccionada
            })
        });

        if (!respuesta.ok) throw new Error("No se pudo enviar la orden.");
        await consultarEstadoCarrera();
    } catch (error) {
        console.error("Error al controlar la carrera:", error);
    }
}

if (botonStart) {
    botonStart.addEventListener("click", function() {
        const accion = carreraIniciada ? "detener" : "iniciar";
        enviarOrdenCarrera(accion);
    });
}

consultarEstadoCarrera();
setInterval(consultarEstadoCarrera, 120);
setInterval(() => sincronizarPosiciones(false), 60);

actualizarPosiciones();

async function actualizarConexiones() {
    try {
        const respuesta = await fetch("/connections");
        if (!respuesta.ok) throw new Error("Error al consultar el servidor");
        const datos = await respuesta.json();
        const elemento = document.getElementById("server-connections");
        if (elemento) elemento.textContent = "CONEXIONES: " + datos.connections;
    } catch (error) {
        console.error("Error al consultar las conexiones:", error);
    }
}

actualizarConexiones();
setInterval(actualizarConexiones, 2000);