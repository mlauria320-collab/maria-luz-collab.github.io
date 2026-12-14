
<?php

session_start();

$usuario = $_POST['usuario'] ?? '';
$clave = $_POST['clave'] ?? '';

if ($usuario == "admin" && $clave == "1234") {

    $_SESSION['administrador'] = $usuario;

    header("Location: panel.php");
    exit();

} else {

    echo "Usuario o contraseña incorrectos.";
}

?>
