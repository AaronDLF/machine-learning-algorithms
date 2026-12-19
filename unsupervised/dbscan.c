// librerias basicas a utilizar en el codigo

#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

// definicion de macros para asignacion numerica a no clasificados y a
// mediciones definidas como ruido
#define UNCLASSIFIED (-2)
#define NOISE (-1)

// definicion de los structs base para trabajar

// struct para representar un punto
typedef struct point {
  double x;     // coordenada x del punto
  double y;     // coordenada y del punto
  int group;    // cluster o agrupacion asociada al punto
  bool visited; // valor booleano para indicar si fue visitado o no este punto
} point;

// almacen para el indice de los puntos
typedef struct index_list {
  size_t *data; // puntero a un bloque de memoria dinamica
  size_t size;  // el tamaño definido dados los puntos que se encuentren en la
                // index_list
  size_t capacity; // capacidad maxima de la index_list, no debe ser superada
                   // por size
} index_list;

// funcion para la liberacion de memoria e inicializacion en ceros

static void list_free(index_list *list) {
  free(list->data);
  list->data =
      NULL; // aqui no es cero porque toca recordar que es un puntero a
            // size_t, no es el valor directamente, colocar cero produce el
            // mismo resultado pero no declara las intenciones directas
  list->size =
      0; // aqui si hablo de valor directamente, por tanto puedo colocar el
         // valor en ceros, accedo por -> ya que es un puntero al struct de
         // index_list y luego se accede al atributo concreto size
  list->capacity = 0;
}

static bool push(index_list *list, size_t index) {
  if (list->size == list->capacity) { // caso para evaluar que el tamaño de lo
                                      // almacenado en la lista coincida con la
                                      // capcidad designada para la misma
    const size_t limit = SIZE_MAX / sizeof(*list->data);
    size_t next; // siguiente tamaño a asignar de limite

    // se evaluan las capacidades futuras (next) a partir de las capacidades
    // actuales
    if (list->capacity == 0) {
      next = 32;
    } else {
      if (list->capacity > limit / 2) {
        next = limit;

      } else {
        next = list->capacity * 2;
      }
    }

    if (next <= list->capacity || next > limit) {
      return false;
    }

    /*TODO : 1. realocacion de memoria y validacion de que la nueva data no sea
     * NULL
     * 2.asignacion de la nueva data y de la siguiente capacidad a evaluar
     **/

    size_t *new_data = realloc(list->data, next * sizeof(*list->data));

    if (new_data == NULL) {
      return false;
    }

    list->data = new_data;
    list->capacity = next;
  }

  /* NOTE :
   *
   * El bloque de memoria dinámico se reserva mediante realloc(),
   * que también puede realizar una reserva inicial cuando data == NULL.
   *
   * El campo data del struct index_list es un único puntero a size_t,
   * que apunta al primer elemento de un arreglo dinámico.
   *
   * La memoria reservada permite almacenar 'capacity' elementos de
   * tipo size_t, no 'capacity' punteros a size_t. */

  /* asignacion del elemento pasado a la funcion para hacer push en la siguiente
  posicion libre del arreglo de tamaño dinamico */
  list->data[list->size] = index;

  // actualizacion de la cantidad de elementos del arreglo
  list->size++;

  // retorno positivo de la ejecucion del push en la funcion
  return true;
}

/* NOTE : creacion de la funcion con retorno booleano para definir la consulta
 de la region para los puntos */

static bool region_query(point *points, size_t n, size_t center,
                         double eps_squared, index_list *neighbors) {
  neighbors->size = 0;

  size_t j = 0;

  for (; j < n; j++) {

    // diferencia entre las coordenadas x del punto actual y el central
    double dx = points[j].x - points[center].x;

    // diferencia entre las coordenadas y del punto actual y el central
    double dy = points[j].y - points[center].y;

    /* validacion para mirar si la distancia de ese punto al centro es menor que
    la epsilon (cuadrada) establecida */
    if ((dx * dx) + (dy * dy) <= eps_squared) {

      /* se aplica la funcion push() pero se valida inmediatamente que no halla
      fallado, en caso de que ocurra se hace un return false como se indica*/
      if (!push(neighbors, j)) {
        return false;
      }
    }
  }
  return true;
}

/* creacion de funcion para indicar por booleano si se completo dbscan,
 * escribira el numero de clusters dentro de cluster_count*/

static bool dbscan(point *pts, size_t n, double eps, size_t min_pts,
                   size_t *cluster_count) {

  /* validacion de parametros de entrada:
   * - `cluster_count` no debe ser NULL.
   * - si hay puntos (n != 0), `pts` no debe ser NULL.
   * - `eps` debe ser finito, positivo y no provocar overflow al elevarlo al
   * cuadrado.
   * - `min_pts` debe ser al menos 1.
   * - `n` no debe exceder INT32_MAX (por consistencia con los
   * indices/etiquetas). */
  if (cluster_count == NULL || (n != 0 && pts == NULL) || !isfinite(eps) ||
      eps <= 0.0 || min_pts == 0 || eps > sqrt(DBL_MAX) ||
      n > (size_t)INT32_MAX)
    return false;

  /* inicializa el contador de clusters en 0. */
  *cluster_count = 0;

  /* recorre todos los puntos para validar sus coordenadas y restablecer su
   * estado. */
  for (size_t i = 0; i < n; i++) {

    /* verifica que las coordenadas (x, y) sean numeros finitos (no NaN ni Inf).
     */
    if (!isfinite((pts + i)->x) || !isfinite((pts + i)->y)) {
      return false;
    }

    /* marca el punto como no visitado y sin cluster asignado. */
    (pts + i)->visited = false;
    (pts + i)->group = UNCLASSIFIED;
  }

  return true;
}
