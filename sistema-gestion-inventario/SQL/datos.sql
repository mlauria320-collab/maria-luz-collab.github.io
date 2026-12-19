-- Carga de categorías
INSERT INTO categorias (nombre) VALUES
('Almacén'),
('Bebidas'),
('Limpieza'),
('Perfumería');

-- Carga de proveedores
INSERT INTO proveedores (razon_social, cuit, telefono, email) VALUES
('Molinos del Este S.A.', '30-71234567-8', '0345-421-1000', 'ventas@molinosdeleste.com.ar'),
('Bebidas Mesopotamia SRL', '30-70987654-3', '0345-422-2000', 'pedidos@bebidasmeso.com.ar'),
('Química Uruguay S.A.', '30-69876543-1', '0345-423-3000', 'contacto@quimicauruguay.com.ar');

-- Carga de productos
INSERT INTO productos (codigo, nombre, descripcion, precio, stock, stock_minimo, id_categoria, id_proveedor) VALUES
('P001', 'Yerba mate 1 kg', 'Paquete de yerba mate de 1 kg', 4500.00, 48, 10, 1, 1),
('P002', 'Aceite de girasol 1,5 L', 'Botella de aceite de girasol', 3200.00, 30, 8, 1, 1),
('P003', 'Fideos tirabuzón 500 g', 'Paquete de fideos tirabuzón', 1450.00, 70, 15, 1, 1),
('P004', 'Gaseosa cola 2,25 L', 'Botella de gaseosa cola', 2900.00, 60, 12, 2, 2),
('P005', 'Agua mineral 2 L', 'Botella de agua mineral', 1300.00, 2, 10, 2, 2),
('P006', 'Lavandina 2 L', 'Botella de lavandina', 1800.00, 4, 6, 3, 3),
('P007', 'Detergente 750 ml', 'Botella de detergente', 2100.00, 25, 6, 3, 3),
('P008', 'Jabón de tocador x3', 'Paquete de tres jabones', 2600.00, 18, 5, 4, 3);

