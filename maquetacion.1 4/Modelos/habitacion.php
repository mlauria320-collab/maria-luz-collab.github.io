
<?php

require_once __DIR__ . "/../conexion.php";

class Habitacion {

    private $conexion;

    public function __construct() {
        $con = new Conexion();
        $this->conexion = $con->conectar();
    }

    public function listar() {
        $sql = "SELECT * FROM habitaciones";
        return $this->conexion->query($sql);
    }

    public function agregar($nombre, $descripcion, $precio, $imagen) {

        $sql = "INSERT INTO habitaciones
                (nombre, descripcion, precio, imagen)
                VALUES (?, ?, ?, ?)";

        $stmt = $this->conexion->prepare($sql);
        $stmt->bind_param("ssds", $nombre, $descripcion, $precio, $imagen);

        return $stmt->execute();
    }

    public function editar($id, $nombre, $descripcion, $precio, $imagen) {

        $sql = "UPDATE habitaciones
                SET nombre = ?, descripcion = ?, precio = ?, imagen = ?
                WHERE id = ?";

        $stmt = $this->conexion->prepare($sql);
        $stmt->bind_param("ssdsi", $nombre, $descripcion, $precio, $imagen, $id);

        return $stmt->execute();
    }

    public function eliminar($id) {

        $sql = "DELETE FROM habitaciones WHERE id = ?";

        $stmt = $this->conexion->prepare($sql);
        $stmt->bind_param("i", $id);

        return $stmt->execute();
    }
}

?>
