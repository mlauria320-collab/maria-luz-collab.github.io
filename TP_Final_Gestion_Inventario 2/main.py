
import tkinter as tk
from tkinter import ttk, messagebox
from db import conectar


# VENTANA PRINCIPAL Y CONFIGURACIÓN VISUAL #

ventana = tk.Tk()
ventana.title("Sistema de Gestión de Inventario")
ventana.geometry("1000x700")
ventana.resizable(False, False)

# Paleta de colores #
COLOR_FONDO = "#EAF0F4"
COLOR_PRINCIPAL = "#243B53"
COLOR_BLANCO = "#FFFFFF"
COLOR_VERDE = "#DCEFE5"
COLOR_ROJO = "red"

ventana.configure(bg=COLOR_FONDO)

# Configuración de estilos #
estilo = ttk.Style()
estilo.theme_use("clam")

# Estilo general de los contenedores #
estilo.configure(
    "TFrame",
    background=COLOR_FONDO
)

# Estilo de los textos #
estilo.configure(
    "TLabel",
    background=COLOR_FONDO,
    foreground=COLOR_PRINCIPAL,
    font=("Arial", 11)
)

# Estilo de los botones #
estilo.configure(
    "TButton",
    background=COLOR_PRINCIPAL,
    foreground=COLOR_BLANCO,
    font=("Arial", 10, "bold"),
    padding=8
)

estilo.map(
    "TButton",
    background=[("active", "#365A78")],
    foreground=[("active", COLOR_BLANCO)]
)

# Estilo de las pestañas #
estilo.configure(
    "TNotebook",
    background=COLOR_FONDO,
    borderwidth=0
)

estilo.configure(
    "TNotebook.Tab",
    background="#D5DFE7",
    foreground=COLOR_PRINCIPAL,
    padding=(18, 8),
    font=("Arial", 10, "bold")
)

estilo.map(
    "TNotebook.Tab",
    background=[("selected", COLOR_PRINCIPAL)],
    foreground=[("selected", COLOR_BLANCO)]
)

# Estilo de las tablas #
estilo.configure(
    "Treeview",
    background=COLOR_BLANCO,
    fieldbackground=COLOR_BLANCO,
    foreground=COLOR_PRINCIPAL,
    rowheight=28,
    font=("Arial", 10)
)

estilo.configure(
    "Treeview.Heading",
    background=COLOR_PRINCIPAL,
    foreground=COLOR_BLANCO,
    font=("Arial", 10, "bold")
)


# TÍTULO PRINCIPAL #

titulo = ttk.Label(
    ventana,
    text="Distribuidora del Litoral",
    font=("Arial", 22, "bold")
)
titulo.pack(pady=(15, 5))

subtitulo = ttk.Label(
    ventana,
    text="Sistema de Gestión de Inventario",
    font=("Arial", 14)
)
subtitulo.pack(pady=(0, 10))


# PESTAÑAS DE NAVEGACIÓN #

pestanas = ttk.Notebook(ventana)
pestanas.pack(fill="both", expand=True, padx=20, pady=10)

pestana_productos = ttk.Frame(pestanas)
pestana_categorias = ttk.Frame(pestanas)
pestana_proveedores = ttk.Frame(pestanas)

pestanas.add(pestana_productos, text="Productos")
pestanas.add(pestana_categorias, text="Categorías")
pestanas.add(pestana_proveedores, text="Proveedores")


# TABLA DE PRODUCTOS #

columnas = (
    "codigo",
    "nombre",
    "precio",
    "stock",
    "categoria",
    "proveedor"
)

tabla_productos = ttk.Treeview(
    pestana_productos,
    columns=columnas,
    show="headings",
    height=17
)

# Encabezados #
tabla_productos.heading("codigo", text="Código")
tabla_productos.heading("nombre", text="Nombre")
tabla_productos.heading("precio", text="Precio")
tabla_productos.heading("stock", text="Stock")
tabla_productos.heading("categoria", text="Categoría")
tabla_productos.heading("proveedor", text="Proveedor")

# Ancho y alineación de columnas #
tabla_productos.column("codigo", width=85, anchor="center")
tabla_productos.column("nombre", width=190)
tabla_productos.column("precio", width=100, anchor="e")
tabla_productos.column("stock", width=75, anchor="center")
tabla_productos.column("categoria", width=130)
tabla_productos.column("proveedor", width=220)

# Etiquetas para destacar productos con stock bajo #
tabla_productos.tag_configure(
    "stock_bajo",
    foreground=COLOR_ROJO
)

tabla_productos.tag_configure(
    "stock_normal",
    foreground="black"
)


# CARGAR PRODUCTOS DESDE LA BASE DE DATOS #

def cargar_productos():

    # Vaciar la tabla antes de volver a cargarla #
    for fila in tabla_productos.get_children():
        tabla_productos.delete(fila)

    conexion = None

    try:
        conexion = conectar()
        cursor = conexion.cursor()

        # Consultar productos junto con sus categorías y proveedores #
        cursor.execute("""
            SELECT
                productos.codigo,
                productos.nombre,
                productos.precio,
                productos.stock,
                productos.stock_minimo,
                categorias.nombre,
                proveedores.razon_social
            FROM productos
            INNER JOIN categorias
                ON productos.id_categoria = categorias.id_categoria
            INNER JOIN proveedores
                ON productos.id_proveedor = proveedores.id_proveedor
            ORDER BY productos.codigo ASC
        """)

        productos = cursor.fetchall()

        # Mostrar cada producto en la tabla #
        for producto in productos:

            valores = (
                producto[0],
                producto[1],
                f"{producto[2]:.2f}",
                producto[3],
                producto[5],
                producto[6]
            )

            # Determinar si el producto tiene stock bajo #
            if producto[3] < producto[4]:
                etiqueta = "stock_bajo"
            else:
                etiqueta = "stock_normal"

            tabla_productos.insert(
                "",
                "end",
                values=valores,
                tags=(etiqueta,)
            )

    except Exception as error:
        messagebox.showerror(
            "Error",
            f"No se pudieron cargar los productos: {error}"
        )

    finally:
        if conexion:
            conexion.close()


# BÚSQUEDA DE PRODUCTOS #

def buscar_productos():

    texto = entrada_busqueda.get().strip()

    # Limpiar la tabla #
    for fila in tabla_productos.get_children():
        tabla_productos.delete(fila)

    conexion = None

    try:
        conexion = conectar()
        cursor = conexion.cursor()

        # Buscar por código o nombre #
        cursor.execute("""
            SELECT
                productos.codigo,
                productos.nombre,
                productos.precio,
                productos.stock,
                productos.stock_minimo,
                categorias.nombre,
                proveedores.razon_social
            FROM productos
            INNER JOIN categorias
                ON productos.id_categoria = categorias.id_categoria
            INNER JOIN proveedores
                ON productos.id_proveedor = proveedores.id_proveedor
            WHERE productos.codigo LIKE ?
               OR productos.nombre LIKE ?
            ORDER BY productos.codigo ASC
        """, (f"%{texto}%", f"%{texto}%"))

        productos = cursor.fetchall()

        # Mostrar los resultados #
        for producto in productos:

            valores = (
                producto[0],
                producto[1],
                f"{producto[2]:.2f}",
                producto[3],
                producto[5],
                producto[6]
            )

            etiqueta = (
                "stock_bajo"
                if producto[3] < producto[4]
                else "stock_normal"
            )

            tabla_productos.insert(
                "",
                "end",
                values=valores,
                tags=(etiqueta,)
            )

        if not productos:
            messagebox.showinfo(
                "Búsqueda",
                "No se encontraron productos."
            )

    except Exception as error:
        messagebox.showerror(
            "Error",
            f"No se pudo realizar la búsqueda: {error}"
        )

    finally:
        if conexion:
            conexion.close()


# FORMULARIO DE BÚSQUEDA #

marco_busqueda = ttk.Frame(pestana_productos)
marco_busqueda.pack(fill="x", padx=10, pady=10)

ttk.Label(
    marco_busqueda,
    text="Buscar producto:"
).pack(side="left", padx=5)

entrada_busqueda = ttk.Entry(
    marco_busqueda,
    width=30
)
entrada_busqueda.pack(side="left", padx=5)

ttk.Button(
    marco_busqueda,
    text="Buscar",
    command=buscar_productos
).pack(side="left", padx=5)

ttk.Button(
    marco_busqueda,
    text="Mostrar todos",
    command=cargar_productos
).pack(side="left", padx=5)

# Permitir buscar presionando Enter #
entrada_busqueda.bind(
    "<Return>",
    lambda evento: buscar_productos()
)


# OBTENER CATEGORÍAS PARA LOS COMBOBOX #

def obtener_categorias():

    conexion = conectar()

    try:
        cursor = conexion.cursor()

        cursor.execute("""
            SELECT id_categoria, nombre
            FROM categorias
            ORDER BY nombre
        """)

        return cursor.fetchall()

    finally:
        conexion.close()


# OBTENER PROVEEDORES PARA LOS COMBOBOX #

def obtener_proveedores():

    conexion = conectar()

    try:
        cursor = conexion.cursor()

        cursor.execute("""
            SELECT id_proveedor, razon_social
            FROM proveedores
            ORDER BY razon_social
        """)

        return cursor.fetchall()

    finally:
        conexion.close()


# VALIDAR DATOS DE LOS PRODUCTOS #

def validar_producto(
    codigo,
    nombre,
    precio,
    stock,
    stock_minimo,
    categoria,
    proveedor
):

    # Verificar campos obligatorios #
    if not codigo or not nombre or not precio:
        messagebox.showwarning(
            "Atención",
            "Completá el código, nombre y precio."
        )
        return None

    if not stock or not stock_minimo:
        messagebox.showwarning(
            "Atención",
            "Completá el stock actual y el stock mínimo."
        )
        return None

    if not categoria or not proveedor:
        messagebox.showwarning(
            "Atención",
            "Seleccioná una categoría y un proveedor."
        )
        return None

    # Verificar tipos de datos y valores permitidos #
    try:
        precio = float(precio.replace(",", "."))
        stock = int(stock)
        stock_minimo = int(stock_minimo)

        if precio <= 0:
            raise ValueError

        if stock < 0 or stock_minimo < 0:
            raise ValueError

    except ValueError:
        messagebox.showerror(
            "Error",
            "Ingresá un precio positivo y stocks enteros no negativos."
        )
        return None

    return precio, stock, stock_minimo


# REGISTRAR UN NUEVO PRODUCTO #

def nuevo_producto():

    ventana_nueva = tk.Toplevel(ventana)
    ventana_nueva.title("Registrar nuevo producto")
    ventana_nueva.geometry("400x570")
    ventana_nueva.resizable(False, False)
    ventana_nueva.transient(ventana)

    ttk.Label(
        ventana_nueva,
        text="Registrar producto",
        font=("Arial", 16, "bold")
    ).pack(pady=15)

    # Campo código #
    ttk.Label(ventana_nueva, text="Código:").pack()
    entrada_codigo = ttk.Entry(ventana_nueva)
    entrada_codigo.pack(pady=3)

    # Campo nombre #
    ttk.Label(ventana_nueva, text="Nombre:").pack()
    entrada_nombre = ttk.Entry(ventana_nueva)
    entrada_nombre.pack(pady=3)

    # Campo descripción #
    ttk.Label(ventana_nueva, text="Descripción:").pack()
    entrada_descripcion = ttk.Entry(ventana_nueva)
    entrada_descripcion.pack(pady=3)

    # Campo precio #
    ttk.Label(ventana_nueva, text="Precio:").pack()
    entrada_precio = ttk.Entry(ventana_nueva)
    entrada_precio.pack(pady=3)

    # Campo stock actual #
    ttk.Label(ventana_nueva, text="Stock actual:").pack()
    entrada_stock = ttk.Entry(ventana_nueva)
    entrada_stock.pack(pady=3)

    # Campo stock mínimo #
    ttk.Label(ventana_nueva, text="Stock mínimo:").pack()
    entrada_stock_minimo = ttk.Entry(ventana_nueva)
    entrada_stock_minimo.pack(pady=3)

    # Selección de categoría #
    ttk.Label(ventana_nueva, text="Categoría:").pack()

    combo_categoria = ttk.Combobox(
        ventana_nueva,
        state="readonly"
    )
    combo_categoria.pack(pady=3)

    # Selección de proveedor #
    ttk.Label(ventana_nueva, text="Proveedor:").pack()

    combo_proveedor = ttk.Combobox(
        ventana_nueva,
        state="readonly"
    )
    combo_proveedor.pack(pady=3)

    # Cargar categorías y proveedores desde la base de datos #
    try:
        categorias = obtener_categorias()
        proveedores = obtener_proveedores()

    except Exception as error:
        messagebox.showerror(
            "Error",
            f"No se pudieron cargar las listas: {error}"
        )
        ventana_nueva.destroy()
        return

    combo_categoria["values"] = [
        categoria[1] for categoria in categorias
    ]

    combo_proveedor["values"] = [
        proveedor[1] for proveedor in proveedores
    ]

    # Relacionar nombres con sus identificadores #
    ids_categorias = {
        categoria[1]: categoria[0]
        for categoria in categorias
    }

    ids_proveedores = {
        proveedor[1]: proveedor[0]
        for proveedor in proveedores
    }

    # GUARDAR EL NUEVO PRODUCTO #

    def guardar_producto():

        codigo = entrada_codigo.get().strip()
        nombre = entrada_nombre.get().strip()
        descripcion = entrada_descripcion.get().strip()
        precio_texto = entrada_precio.get().strip()
        stock_texto = entrada_stock.get().strip()
        minimo_texto = entrada_stock_minimo.get().strip()

        categoria = combo_categoria.get()
        proveedor = combo_proveedor.get()

        # Validar los datos ingresados #
        datos = validar_producto(
            codigo,
            nombre,
            precio_texto,
            stock_texto,
            minimo_texto,
            categoria,
            proveedor
        )

        if datos is None:
            return

        precio, stock, stock_minimo = datos

        conexion = None

        try:
            conexion = conectar()
            cursor = conexion.cursor()

            # Insertar el producto
            cursor.execute("""
                INSERT INTO productos (
                    codigo,
                    nombre,
                    descripcion,
                    precio,
                    stock,
                    stock_minimo,
                    id_categoria,
                    id_proveedor
                )
                VALUES (?, ?, ?, ?, ?, ?, ?, ?)
            """, (
                codigo,
                nombre,
                descripcion,
                precio,
                stock,
                stock_minimo,
                ids_categorias[categoria],
                ids_proveedores[proveedor]
            ))

            conexion.commit()

            messagebox.showinfo(
                "Éxito",
                "El producto se guardó correctamente."
            )

            cargar_productos()
            ventana_nueva.destroy()

        except Exception as error:

            if conexion:
                conexion.rollback()

            messagebox.showerror(
                "Error",
                f"No se pudo guardar el producto: {error}"
            )

        finally:
            if conexion:
                conexion.close()

    # Botón para guardar #
    ttk.Button(
        ventana_nueva,
        text="Guardar producto",
        command=guardar_producto
    ).pack(pady=15)


# ELIMINAR UN PRODUCTO #

def eliminar_producto():

    # Comprobar que haya un producto seleccionado #
    seleccionado = tabla_productos.selection()

    if not seleccionado:
        messagebox.showwarning(
            "Atención",
            "Primero seleccioná un producto de la tabla."
        )
        return

    datos = tabla_productos.item(
        seleccionado[0],
        "values"
    )

    codigo = datos[0]
    nombre = datos[1]

    # Solicitar confirmación #
    confirmar = messagebox.askyesno(
        "Confirmar eliminación",
        f"¿Querés eliminar el producto {nombre}?"
    )

    if not confirmar:
        return

    conexion = None

    try:
        conexion = conectar()
        cursor = conexion.cursor()

        # Eliminar el producto seleccionado #
        cursor.execute(
            "DELETE FROM productos WHERE codigo = ?",
            (codigo,)
        )

        if cursor.rowcount == 0:
            raise Exception("El producto ya no existe.")

        conexion.commit()

        messagebox.showinfo(
            "Éxito",
            "El producto se eliminó correctamente."
        )

        cargar_productos()

    except Exception as error:

        if conexion:
            conexion.rollback()

        messagebox.showerror(
            "Error",
            f"No se pudo eliminar el producto: {error}"
        )

    finally:
        if conexion:
            conexion.close()


# MODIFICAR UN PRODUCTO #

def modificar_producto():

    # Comprobar que haya un producto seleccionado #
    seleccionado = tabla_productos.selection()

    if not seleccionado:
        messagebox.showwarning(
            "Atención",
            "Primero seleccioná un producto de la tabla."
        )
        return

    datos = tabla_productos.item(
        seleccionado[0],
        "values"
    )

    codigo_original = datos[0]

    conexion = None

    # Obtener los datos completos del producto #
    try:
        conexion = conectar()
        cursor = conexion.cursor()

        cursor.execute("""
            SELECT
                productos.id_producto,
                productos.codigo,
                productos.nombre,
                productos.descripcion,
                productos.precio,
                productos.stock,
                productos.stock_minimo,
                categorias.nombre,
                proveedores.razon_social
            FROM productos
            INNER JOIN categorias
                ON productos.id_categoria = categorias.id_categoria
            INNER JOIN proveedores
                ON productos.id_proveedor = proveedores.id_proveedor
            WHERE productos.codigo = ?
        """, (codigo_original,))

        producto = cursor.fetchone()

    except Exception as error:
        messagebox.showerror(
            "Error",
            f"No se pudo consultar el producto: {error}"
        )
        return

    finally:
        if conexion:
            conexion.close()

    if not producto:
        messagebox.showerror(
            "Error",
            "No se encontró el producto."
        )
        return

    # Crear ventana de modificación #
    ventana_modificar = tk.Toplevel(ventana)
    ventana_modificar.title("Modificar producto")
    ventana_modificar.geometry("400x570")
    ventana_modificar.resizable(False, False)
    ventana_modificar.transient(ventana)

    ttk.Label(
        ventana_modificar,
        text="Modificar producto",
        font=("Arial", 16, "bold")
    ).pack(pady=15)

    # Campo código #
    ttk.Label(ventana_modificar, text="Código:").pack()
    entrada_codigo = ttk.Entry(ventana_modificar)
    entrada_codigo.pack(pady=3)
    entrada_codigo.insert(0, producto[1])

    # Campo nombre #
    ttk.Label(ventana_modificar, text="Nombre:").pack()
    entrada_nombre = ttk.Entry(ventana_modificar)
    entrada_nombre.pack(pady=3)
    entrada_nombre.insert(0, producto[2])

    # Campo descripción #
    ttk.Label(ventana_modificar, text="Descripción:").pack()
    entrada_descripcion = ttk.Entry(ventana_modificar)
    entrada_descripcion.pack(pady=3)
    entrada_descripcion.insert(0, producto[3] or "")

    # Campo precio #
    ttk.Label(ventana_modificar, text="Precio:").pack()
    entrada_precio = ttk.Entry(ventana_modificar)
    entrada_precio.pack(pady=3)
    entrada_precio.insert(0, producto[4])

    # Campo stock actual #
    ttk.Label(ventana_modificar, text="Stock actual:").pack()
    entrada_stock = ttk.Entry(ventana_modificar)
    entrada_stock.pack(pady=3)
    entrada_stock.insert(0, producto[5])

    # Campo stock mínimo #
    ttk.Label(ventana_modificar, text="Stock mínimo:").pack()
    entrada_stock_minimo = ttk.Entry(ventana_modificar)
    entrada_stock_minimo.pack(pady=3)
    entrada_stock_minimo.insert(0, producto[6])

    # Selección de categoría #
    ttk.Label(ventana_modificar, text="Categoría:").pack()

    combo_categoria = ttk.Combobox(
        ventana_modificar,
        state="readonly"
    )
    combo_categoria.pack(pady=3)

    # Selección de proveedor #
    ttk.Label(ventana_modificar, text="Proveedor:").pack()

    combo_proveedor = ttk.Combobox(
        ventana_modificar,
        state="readonly"
    )
    combo_proveedor.pack(pady=3)

    # Cargar categorías y proveedores #
    try:
        categorias = obtener_categorias()
        proveedores = obtener_proveedores()

    except Exception as error:
        messagebox.showerror(
            "Error",
            f"No se pudieron cargar las listas: {error}"
        )
        ventana_modificar.destroy()
        return

    combo_categoria["values"] = [
        categoria[1] for categoria in categorias
    ]

    combo_proveedor["values"] = [
        proveedor[1] for proveedor in proveedores
    ]

    # Relacionar nombres con identificadores #
    ids_categorias = {
        categoria[1]: categoria[0]
        for categoria in categorias
    }

    ids_proveedores = {
        proveedor[1]: proveedor[0]
        for proveedor in proveedores
    }

    # Mostrar los valores actuales #
    combo_categoria.set(producto[7])
    combo_proveedor.set(producto[8])

    # GUARDAR LOS CAMBIOS DEL PRODUCTO #

    def guardar_cambios():

        codigo = entrada_codigo.get().strip()
        nombre = entrada_nombre.get().strip()
        descripcion = entrada_descripcion.get().strip()
        precio_texto = entrada_precio.get().strip()
        stock_texto = entrada_stock.get().strip()
        minimo_texto = entrada_stock_minimo.get().strip()

        categoria = combo_categoria.get()
        proveedor = combo_proveedor.get()

        # Validar los datos #
        datos = validar_producto(
            codigo,
            nombre,
            precio_texto,
            stock_texto,
            minimo_texto,
            categoria,
            proveedor
        )

        if datos is None:
            return

        precio, stock, stock_minimo = datos

        conexion = None

        try:
            conexion = conectar()
            cursor = conexion.cursor()

            # Actualizar el registro #
            cursor.execute("""
                UPDATE productos
                SET
                    codigo = ?,
                    nombre = ?,
                    descripcion = ?,
                    precio = ?,
                    stock = ?,
                    stock_minimo = ?,
                    id_categoria = ?,
                    id_proveedor = ?
                WHERE id_producto = ?
            """, (
                codigo,
                nombre,
                descripcion,
                precio,
                stock,
                stock_minimo,
                ids_categorias[categoria],
                ids_proveedores[proveedor],
                producto[0]
            ))

            if cursor.rowcount == 0:
                raise Exception(
                    "No se encontró el producto para modificar."
                )

            conexion.commit()

            messagebox.showinfo(
                "Éxito",
                "El producto se modificó correctamente."
            )

            cargar_productos()
            ventana_modificar.destroy()

        except Exception as error:

            if conexion:
                conexion.rollback()

            messagebox.showerror(
                "Error",
                f"No se pudo modificar el producto: {error}"
            )

        finally:
            if conexion:
                conexion.close()

    # Botón para guardar cambios #
    ttk.Button(
        ventana_modificar,
        text="Guardar cambios",
        command=guardar_cambios
    ).pack(pady=15)


# BOTONES DE LA PESTAÑA PRODUCTOS #
marco_botones = ttk.Frame(pestana_productos)
marco_botones.pack(fill="x", padx=10, pady=5)

ttk.Button(
    marco_botones,
    text="Nuevo producto",
    command=nuevo_producto
).pack(side="left", padx=5)

ttk.Button(
    marco_botones,
    text="Modificar producto",
    command=modificar_producto
).pack(side="left", padx=5)

ttk.Button(
    marco_botones,
    text="Eliminar producto",
    command=eliminar_producto
).pack(side="left", padx=5)


# TABLA DE PRODUCTOS Y BARRA DE DESPLAZAMIENTO #

marco_tabla = ttk.Frame(pestana_productos)
marco_tabla.pack(
    fill="both",
    expand=True,
    padx=10,
    pady=10
)

scroll_vertical = ttk.Scrollbar(
    marco_tabla,
    orient="vertical",
    command=tabla_productos.yview
)

tabla_productos.configure(
    yscrollcommand=scroll_vertical.set
)

tabla_productos.pack(
    side="left",
    fill="both",
    expand=True
)

scroll_vertical.pack(
    side="right",
    fill="y"
)


# PESTAÑA DE ADMINISTRACIÓN DE CATEGORÍAS #

ttk.Label(
    pestana_categorias,
    text="Administración de categorías",
    font=("Arial", 16, "bold")
).pack(pady=15)

# Tabla de categorías #
tabla_categorias = ttk.Treeview(
    pestana_categorias,
    columns=("id", "nombre"),
    show="headings",
    height=12
)

tabla_categorias.heading("id", text="ID")
tabla_categorias.heading("nombre", text="Nombre")

tabla_categorias.column(
    "id",
    width=100,
    anchor="center"
)

tabla_categorias.column(
    "nombre",
    width=300
)

tabla_categorias.pack(pady=10)


# CARGAR CATEGORÍAS #

def cargar_categorias():

    # Limpiar la tabla #
    for fila in tabla_categorias.get_children():
        tabla_categorias.delete(fila)

    conexion = None

    try:
        conexion = conectar()
        cursor = conexion.cursor()

        cursor.execute("""
            SELECT id_categoria, nombre
            FROM categorias
            ORDER BY nombre
        """)

        categorias = cursor.fetchall()

        for categoria in categorias:
            tabla_categorias.insert(
                "",
                "end",
                values=categoria
            )

    except Exception as error:
        messagebox.showerror(
            "Error",
            f"No se pudieron cargar las categorías: {error}"
        )

    finally:
        if conexion:
            conexion.close()


# AGREGAR UNA CATEGORÍA #

def agregar_categoria():

    nombre = entrada_categoria.get().strip()

    if not nombre:
        messagebox.showwarning(
            "Atención",
            "Ingresá el nombre de la categoría."
        )
        return

    conexion = None

    try:
        conexion = conectar()
        cursor = conexion.cursor()

        cursor.execute(
            "INSERT INTO categorias (nombre) VALUES (?)",
            (nombre,)
        )

        conexion.commit()

        entrada_categoria.delete(0, tk.END)

        cargar_categorias()

        messagebox.showinfo(
            "Éxito",
            "La categoría se agregó correctamente."
        )

    except Exception as error:

        if conexion:
            conexion.rollback()

        messagebox.showerror(
            "Error",
            f"No se pudo agregar la categoría: {error}"
        )

    finally:
        if conexion:
            conexion.close()


# MODIFICAR UNA CATEGORÍA #

def modificar_categoria():

    seleccionado = tabla_categorias.selection()

    if not seleccionado:
        messagebox.showwarning(
            "Atención",
            "Seleccioná una categoría de la tabla."
        )
        return

    datos = tabla_categorias.item(
        seleccionado[0],
        "values"
    )

    id_categoria = datos[0]
    nombre_nuevo = entrada_categoria.get().strip()

    if not nombre_nuevo:
        messagebox.showwarning(
            "Atención",
            "Ingresá el nuevo nombre en el campo de texto."
        )
        return

    conexion = None

    try:
        conexion = conectar()
        cursor = conexion.cursor()

        cursor.execute("""
            UPDATE categorias
            SET nombre = ?
            WHERE id_categoria = ?
        """, (nombre_nuevo, id_categoria))

        conexion.commit()

        entrada_categoria.delete(0, tk.END)

        cargar_categorias()

        # Actualizar los nombres de categorías en la tabla de productos #
        cargar_productos()

        messagebox.showinfo(
            "Éxito",
            "La categoría se modificó correctamente."
        )

    except Exception as error:

        if conexion:
            conexion.rollback()

        messagebox.showerror(
            "Error",
            f"No se pudo modificar la categoría: {error}"
        )

    finally:
        if conexion:
            conexion.close()


# ELIMINAR UNA CATEGORÍA #

def eliminar_categoria():

    seleccionado = tabla_categorias.selection()

    if not seleccionado:
        messagebox.showwarning(
            "Atención",
            "Seleccioná una categoría de la tabla."
        )
        return

    datos = tabla_categorias.item(
        seleccionado[0],
        "values"
    )

    id_categoria = datos[0]
    nombre = datos[1]

    confirmar = messagebox.askyesno(
        "Confirmar eliminación",
        f"¿Querés eliminar la categoría {nombre}?"
    )

    if not confirmar:
        return

    conexion = None

    try:
        conexion = conectar()
        cursor = conexion.cursor()

        cursor.execute(
            "DELETE FROM categorias WHERE id_categoria = ?",
            (id_categoria,)
        )

        conexion.commit()

        cargar_categorias()

        messagebox.showinfo(
            "Éxito",
            "La categoría se eliminó correctamente."
        )

    except Exception:

        if conexion:
            conexion.rollback()

        messagebox.showerror(
            "No se puede eliminar",
            "No se pudo eliminar la categoría.\n"
            "Es posible que tenga productos asociados."
        )

    finally:
        if conexion:
            conexion.close()


# FORMULARIO Y BOTONES DE CATEGORÍAS #
marco_categoria = ttk.Frame(pestana_categorias)
marco_categoria.pack(pady=10)

ttk.Label(
    marco_categoria,
    text="Nombre de la categoría:"
).pack(side="left", padx=5)

entrada_categoria = ttk.Entry(
    marco_categoria,
    width=30
)
entrada_categoria.pack(side="left", padx=5)

# Botones de administración #
marco_botones_categoria = ttk.Frame(pestana_categorias)
marco_botones_categoria.pack(pady=10)

ttk.Button(
    marco_botones_categoria,
    text="Agregar",
    command=agregar_categoria
).pack(side="left", padx=5)

ttk.Button(
    marco_botones_categoria,
    text="Modificar",
    command=modificar_categoria
).pack(side="left", padx=5)

ttk.Button(
    marco_botones_categoria,
    text="Eliminar",
    command=eliminar_categoria
).pack(side="left", padx=5)


# SELECCIONAR UNA CATEGORÍA DE LA TABLA #

def seleccionar_categoria(event):

    seleccionado = tabla_categorias.selection()

    if seleccionado:
        datos = tabla_categorias.item(
            seleccionado[0],
            "values"
        )

        entrada_categoria.delete(0, tk.END)
        entrada_categoria.insert(0, datos[1])


tabla_categorias.bind(
    "<<TreeviewSelect>>",
    seleccionar_categoria
)


# PESTAÑA DE ADMINISTRACIÓN DE PROVEEDORES #

ttk.Label(
    pestana_proveedores,
    text="Administración de proveedores",
    font=("Arial", 16, "bold")
).pack(pady=15)

# Tabla de proveedores
tabla_proveedores = ttk.Treeview(
    pestana_proveedores,
    columns=("id", "razon_social", "cuit", "telefono", "email"),
    show="headings",
    height=12
)

tabla_proveedores.heading("id", text="ID")
tabla_proveedores.heading("razon_social", text="Razón social")
tabla_proveedores.heading("cuit", text="CUIT")
tabla_proveedores.heading("telefono", text="Teléfono")
tabla_proveedores.heading("email", text="Email")

tabla_proveedores.column("id", width=50, anchor="center")
tabla_proveedores.column("razon_social", width=210)
tabla_proveedores.column("cuit", width=130, anchor="center")
tabla_proveedores.column("telefono", width=130, anchor="center")
tabla_proveedores.column("email", width=230)

tabla_proveedores.pack(pady=10)


# CARGAR PROVEEDORES #

def cargar_proveedores():

    # Limpiar la tabla
    for fila in tabla_proveedores.get_children():
        tabla_proveedores.delete(fila)

    conexion = None

    try:
        conexion = conectar()
        cursor = conexion.cursor()

        cursor.execute("""
            SELECT
                id_proveedor,
                razon_social,
                cuit,
                telefono,
                email
            FROM proveedores
            ORDER BY razon_social
        """)

        proveedores = cursor.fetchall()

        for proveedor in proveedores:
            tabla_proveedores.insert(
                "",
                "end",
                values=proveedor
            )

    except Exception as error:
        messagebox.showerror(
            "Error",
            f"No se pudieron cargar los proveedores: {error}"
        )

    finally:
        if conexion:
            conexion.close()


# AGREGAR UN PROVEEDOR #

def agregar_proveedor():

    razon_social = entrada_razon_social.get().strip()
    cuit = entrada_cuit.get().strip()
    telefono = entrada_telefono.get().strip()
    email = entrada_email.get().strip()

    # Validar campos obligatorios #
    if not razon_social or not cuit:
        messagebox.showwarning(
            "Atención",
            "La razón social y el CUIT son obligatorios."
        )
        return

    # Validar formato básico del CUIT #
    if (
        len(cuit) != 13
        or cuit[2] != "-"
        or cuit[11] != "-"
        or not cuit[:2].isdigit()
        or not cuit[3:11].isdigit()
        or not cuit[12].isdigit()
    ):
        messagebox.showwarning(
            "Atención",
            "Ingresá el CUIT con el formato XX-XXXXXXXX-X."
        )
        return

    conexion = None

    try:
        conexion = conectar()
        cursor = conexion.cursor()

        cursor.execute("""
            INSERT INTO proveedores (
                razon_social,
                cuit,
                telefono,
                email
            )
            VALUES (?, ?, ?, ?)
        """, (razon_social, cuit, telefono, email))

        conexion.commit()

        limpiar_formulario_proveedor()
        cargar_proveedores()

        messagebox.showinfo(
            "Éxito",
            "El proveedor se agregó correctamente."
        )

    except Exception as error:

        if conexion:
            conexion.rollback()

        messagebox.showerror(
            "Error",
            f"No se pudo agregar el proveedor: {error}"
        )

    finally:
        if conexion:
            conexion.close()


# MODIFICAR UN PROVEEDOR #

def modificar_proveedor():

    seleccionado = tabla_proveedores.selection()

    if not seleccionado:
        messagebox.showwarning(
            "Atención",
            "Seleccioná un proveedor de la tabla."
        )
        return

    datos = tabla_proveedores.item(
        seleccionado[0],
        "values"
    )

    id_proveedor = datos[0]

    razon_social = entrada_razon_social.get().strip()
    cuit = entrada_cuit.get().strip()
    telefono = entrada_telefono.get().strip()
    email = entrada_email.get().strip()

    # Validar campos obligatorios #
    if not razon_social or not cuit:
        messagebox.showwarning(
            "Atención",
            "La razón social y el CUIT son obligatorios."
        )
        return

    # Validar formato básico del CUIT #
    if (
        len(cuit) != 13
        or cuit[2] != "-"
        or cuit[11] != "-"
        or not cuit[:2].isdigit()
        or not cuit[3:11].isdigit()
        or not cuit[12].isdigit()
    ):
        messagebox.showwarning(
            "Atención",
            "Ingresá el CUIT con el formato XX-XXXXXXXX-X."
        )
        return

    conexion = None

    try:
        conexion = conectar()
        cursor = conexion.cursor()

        cursor.execute("""
            UPDATE proveedores
            SET
                razon_social = ?,
                cuit = ?,
                telefono = ?,
                email = ?
            WHERE id_proveedor = ?
        """, (
            razon_social,
            cuit,
            telefono,
            email,
            id_proveedor
        ))

        conexion.commit()

        limpiar_formulario_proveedor()
        cargar_proveedores()

        # Actualizar los nombres de proveedores en la tabla de productos
        cargar_productos()

        messagebox.showinfo(
            "Éxito",
            "El proveedor se modificó correctamente."
        )

    except Exception as error:

        if conexion:
            conexion.rollback()

        messagebox.showerror(
            "Error",
            f"No se pudo modificar el proveedor: {error}"
        )

    finally:
        if conexion:
            conexion.close()



# ELIMINAR UN PROVEEDOR #

def eliminar_proveedor():

    seleccionado = tabla_proveedores.selection()

    if not seleccionado:
        messagebox.showwarning(
            "Atención",
            "Seleccioná un proveedor de la tabla."
        )
        return

    datos = tabla_proveedores.item(
        seleccionado[0],
        "values"
    )

    id_proveedor = datos[0]
    razon_social = datos[1]

    # Solicitar confirmación
    confirmar = messagebox.askyesno(
        "Confirmar eliminación",
        f"¿Querés eliminar el proveedor {razon_social}?"
    )

    if not confirmar:
        return

    conexion = None

    try:
        conexion = conectar()
        cursor = conexion.cursor()

        cursor.execute(
            "DELETE FROM proveedores WHERE id_proveedor = ?",
            (id_proveedor,)
        )

        conexion.commit()

        limpiar_formulario_proveedor()
        cargar_proveedores()

        messagebox.showinfo(
            "Éxito",
            "El proveedor se eliminó correctamente."
        )

    except Exception:

        if conexion:
            conexion.rollback()

        messagebox.showerror(
            "No se puede eliminar",
            "No se pudo eliminar el proveedor.\n"
            "Es posible que tenga productos asociados."
        )

    finally:
        if conexion:
            conexion.close()



# LIMPIAR EL FORMULARIO DE PROVEEDORES # 

def limpiar_formulario_proveedor():

    entrada_razon_social.delete(0, tk.END)
    entrada_cuit.delete(0, tk.END)
    entrada_telefono.delete(0, tk.END)
    entrada_email.delete(0, tk.END)


# SELECCIONAR UN PROVEEDOR DE LA TABLA # 

def seleccionar_proveedor(event):

    seleccionado = tabla_proveedores.selection()

    if seleccionado:
        datos = tabla_proveedores.item(
            seleccionado[0],
            "values"
        )

        limpiar_formulario_proveedor()

        entrada_razon_social.insert(0, datos[1])
        entrada_cuit.insert(0, datos[2])
        entrada_telefono.insert(0, datos[3] or "")
        entrada_email.insert(0, datos[4] or "")


tabla_proveedores.bind(
    "<<TreeviewSelect>>",
    seleccionar_proveedor
)


# FORMULARIO DE PROVEEDORES # 

marco_formulario_proveedor = ttk.Frame(pestana_proveedores)
marco_formulario_proveedor.pack(pady=3)

# Razón social
ttk.Label(
    marco_formulario_proveedor,
    text="Razón social:"
).grid(row=0, column=0, padx=5, pady=5, sticky="e")

entrada_razon_social = ttk.Entry(
    marco_formulario_proveedor,
    width=30
)
entrada_razon_social.grid(row=0, column=1, padx=5, pady=5)

# CUIT
ttk.Label(
    marco_formulario_proveedor,
    text="CUIT:"
).grid(row=1, column=0, padx=5, pady=5, sticky="e")

entrada_cuit = ttk.Entry(
    marco_formulario_proveedor,
    width=30
)
entrada_cuit.grid(row=1, column=1, padx=5, pady=5)

# Teléfono
ttk.Label(
    marco_formulario_proveedor,
    text="Teléfono:"
).grid(row=2, column=0, padx=5, pady=5, sticky="e")

entrada_telefono = ttk.Entry(
    marco_formulario_proveedor,
    width=30
)
entrada_telefono.grid(row=2, column=1, padx=5, pady=5)

# Email
ttk.Label(
    marco_formulario_proveedor,
    text="Email:"
).grid(row=3, column=0, padx=5, pady=5, sticky="e")

entrada_email = ttk.Entry(
    marco_formulario_proveedor,
    width=30
)
entrada_email.grid(row=3, column=1, padx=5, pady=5)



# BOTONES DE ADMINISTRACIÓN DE PROVEEDORES #

marco_botones_proveedor = ttk.Frame(pestana_proveedores)
marco_botones_proveedor.pack(pady=10)

ttk.Button(
    marco_botones_proveedor,
    text="Agregar",
    command=agregar_proveedor
).pack(side="left", padx=5)

ttk.Button(
    marco_botones_proveedor,
    text="Modificar",
    command=modificar_proveedor
).pack(side="left", padx=5)

ttk.Button(
    marco_botones_proveedor,
    text="Eliminar",
    command=eliminar_proveedor
).pack(side="left", padx=5)

ttk.Button(
    marco_botones_proveedor,
    text="Limpiar",
    command=limpiar_formulario_proveedor
).pack(side="left", padx=5)


# ==================================================
# 32. INICIAR LA APLICACIÓN
# ==================================================

# Cargar los datos iniciales de las tablas
cargar_categorias()
cargar_proveedores()
cargar_productos()

# Mantener abierta la ventana principal
ventana.mainloop()
