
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

function enviarOrden(dispositivo, estado, idTexto, textoNuevo)
{
    fetch(NODERED + dispositivo, {
        method: 'POST',
        body: estado
    })
    .then(respuesta => {
        if(!respuesta.ok) throw new Error('Respuesta ' + respuesta.status);
        console.log('Orden enviada:', dispositivo, estado);

        //Sólo se cambia el texto de la etiqueta si la orden ha llegado bien
        if(idTexto)
        {
            document.getElementById(idTexto).textContent = textoNuevo;
        }
    })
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
        //Nivel del agua -> entre 0 y 100
        const nivel = Number(await leerSensor('nivel'));
        document.getElementById('valor-nivel').textContent = nivel;
        document.getElementById('barra-nivel').style.width = nivel + '%';

        //Para que se cambie el texto según el nivel que se haya leído
        let textoNivel = 'Normal';
        if(nivel < 30)
        {
            textoNivel = 'Bajo';
        }
        else if(nivel > 80)
        {
            textoNivel = 'Alto';
        }
        document.getElementById('estado-nivel').textContent = textoNivel;

        //Luz -> oscuro o luminoso
        const luz = (await leerSensor('luz')).toUpperCase();
        const esOscuro = luz == 'OSCURO';
        document.getElementById('valor-luz').textContent = esOscuro ? 'Oscuro' : 'Luminoso';

        const estadoLuz = document.getElementById('estado-luz');
        estadoLuz.textContent = esOscuro ? 'Oscuro' : 'Luminoso';
        estadoLuz.classList.toggle('estado-oscuro', esOscuro);

        //Vibración -> Alerta u Ok
        const vibracion = (await leerSensor('vibracion')).toUpperCase();
        const hayAlerta = vibracion == 'ALERTA';
        document.getElementById('valor-vibracion').textContent = hayAlerta ? 'Vibración detectada' : '---';
        document.getElementById('estado-vibracion').textContent = hayAlerta ? 'Con alertas' : 'Sin alertas';

    } catch (error) {
        console.error('Error leyendo los sensores: ', error);
        
    }
}

//Se repite cada 2 segundos
setInterval(actualizarSensor, 2000);
actualizarSensor();