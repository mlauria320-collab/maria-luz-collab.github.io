
<?php

session_start();

if (!isset($_SESSION['administrador'])) {
    header("Location: ../Vistas/login.php");
    exit();
}

?>

<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="UTF-8">
    <title>Panel de administración</title>
    <link href="https://cdn.jsdelivr.net/npm/bootstrap@5.3.3/dist/css/bootstrap.min.css" rel="stylesheet">
</head>

<body class="bg-light">

<div class="container mt-5">

    <h2>Panel de administración del hotel</h2>

    <p>Bienvenido, administrador.</p>

    <a href="habitaciones.php" class="btn btn-primary">
        Gestionar habitaciones
    </a>

    <a href="cerrar.php" class="btn btn-danger">
        Cerrar sesión
    </a>

</div>

</body>
</html>
