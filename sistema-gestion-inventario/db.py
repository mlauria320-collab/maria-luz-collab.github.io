import sqlite3
from pathlib import Path

# Ubicación de la base de datos
RUTA_DB = Path(__file__).resolve().parent / "inventario.db"


def conectar():
    conexion = sqlite3.connect(RUTA_DB)

    # Activar las claves foráneas
    conexion.execute("PRAGMA foreign_keys = ON")

    return conexion

