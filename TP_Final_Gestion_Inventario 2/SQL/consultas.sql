-- Consulta 1: Listado de productos con categoría y proveedor

SELECT
    productos.codigo,
    productos.nombre,
    productos.precio,
    productos.stock,
    categorias.nombre AS categoria,
    proveedores.razon_social AS proveedor
FROM productos
INNER JOIN categorias
    ON productos.id_categoria = categorias.id_categoria
INNER JOIN proveedores
    ON productos.id_proveedor = proveedores.id_proveedor; 


    -- Consulta 2: Productos con stock por debajo del mínimo

SELECT
    codigo,
    nombre,
    stock,
    stock_minimo
FROM productos
WHERE stock < stock_minimo;

-- Consulta 3: Cantidad de productos y valor del inventario por categoría

SELECT
    categorias.nombre AS categoria,
    COUNT(productos.id_producto) AS cantidad_productos,
    SUM(productos.precio * productos.stock) AS valor_inventario
FROM categorias
INNER JOIN productos
    ON categorias.id_categoria = productos.id_categoria
GROUP BY categorias.id_categoria, categorias.nombre;

-- Consulta 4: Proveedores sin productos asociados

SELECT
    proveedores.id_proveedor,
    proveedores.razon_social
FROM proveedores
LEFT JOIN productos
    ON proveedores.id_proveedor = productos.id_proveedor
WHERE productos.id_producto IS NULL;

