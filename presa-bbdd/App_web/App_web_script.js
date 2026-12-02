
/*NAVEGACIÓN DEL MENÚ LATERAL*/
/*Seleccionamos todos los enlaces del menú*/
const enlacesMenu = document.querySelectorAll(
    ".menu-lateral nav a"
);

/*Seleccionamos todas las secciones de la página*/
const secciones = document.querySelectorAll(".pagina");


/*Recorremos todos los enlaces del menú*/
enlacesMenu.forEach(function(enlace) {

    /*Detectamos cuándo el usuario pulsa un enlace*/
    enlace.addEventListener("click", function(event) {

        /*Evitamos que la página salte automáticamente*/
        event.preventDefault();

        /*Obtenemos el nombre de la sección seleccionada*/
        const seccionSeleccionada = enlace.dataset.section;


        /*Ocultamos todas las secciones*/
        secciones.forEach(function(seccion) {
            seccion.hidden = true;
        });

        /*Mostramos únicamente la sección seleccionada*/
        document.getElementById(seccionSeleccionada).hidden = false;

        /*Quitamos la clase activo de todos los enlaces*/
        enlacesMenu.forEach(function(item) {
            item.classList.remove("activo");
        });

        /*Añadimos activo al enlace seleccionado*/
        enlace.classList.add("activo");

    });

});



/*PARA CONFIGURAR LOS BOTONES DE LOS ACTUADORES CON NODERED*/
//Dirección de NodeRED
const NODERED = 'http://192.168.1.146:1880/';

function enviarOrden(dispositivo, estado)
{
    fetch(NODERED + dispositivo, {
        method: 'POST',
        body: estado
    })
    .then(() => console.log('Orden enviada: ', dispositivo, estado))
    .catch(error => console.error('Error: ', error));
}


//Para leer el sensor y que se devuelva el valor
async function leerSensor(nombre)
{
    const respuesta = await fetch(NODERED + nombre);
    return (await respuesta.text()).trim();
}

//Actualizamos sensores en la página
async function actualizarSensor()
{
    try {
        const nivel = await leerSensor('nivel');
        document.getElementById('valor-nivel').textContent = nivel;
        document.getElementById('barra-nivel').style.width = nivel + '%';

        document.getElementById('valor-luz').textContent = await leerSensor('luz');
        document.getElementById('valor-vibracion').textContent = await leerSensor('vibracion');

    } catch (error) {
        console.error('Error leyendo los sensores: ', error);
        
    }
}

//Se repite cada 2 segundos
setInterval(actualizarSensores, 2000);
actualizarSensores();