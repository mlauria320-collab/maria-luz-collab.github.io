
<?php

require_once __DIR__ . "/../Modelos/habitacion.php";

class ControladorHabitacion {

    private $habitacion;

    public function __construct() {
        $this->habitacion = new Habitacion();
    }

    public function listar() {
        return $this->habitacion->listar();
    }

    public function agregar($nombre, $descripcion, $precio, $imagen) {
        return $this->habitacion->agregar($nombre, $descripcion, $precio, $imagen);
    }

    public function editar($id, $nombre, $descripcion, $precio, $imagen) {
        return $this->habitacion->editar($id, $nombre, $descripcion, $precio, $imagen);
    }

    public function eliminar($id) {
        return $this->habitacion->eliminar($id);
    }
}

?>
