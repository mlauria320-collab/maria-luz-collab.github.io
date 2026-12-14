
<?php

class Conexion {

    public function conectar() {

        $conexion = new mysqli(
            "localhost",
            "root",
            "",
            "hotel_db"
        );

        if ($conexion->connect_error) {
            die("Error de conexion: " . $conexion->connect_error);
        }

        $conexion->set_charset("utf8");

        return $conexion;
    }
}

?>
