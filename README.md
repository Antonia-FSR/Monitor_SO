# Tarea 2 - Sistemas Operativos 2026: Lectores y escritores
Tarea de 501251-1 SISTEMAS OPERATIVOS
## Requisitos:
```
Linux, g++ con C++17, make y bash
```
## Compilación:
```
make            # genera ./rw
make tsan       # versión con ThreadSanitizer (./rw_tsan)
```
## Ejecución:
Tras ejecutar `make` se generará un archivo llamado `rw` en la carpeta, y tras ejecutar `make tsan` se generará `rw_tsan`, que es lo mismo pero compilado con ThreadSanitizer.
1. Corra el comando `./rw` seguido de los parámetros para ejecutar el programa:
```
./rw <modo> <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]
```
2. Corra el comando `./rw_tsan` seguido de los parámetros para ejecutar el programa:
```
./rw_tsan <modo> <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]
```
### Parámetros:
- modo: cond | atomic
- politica: lectores | escritores | fifo &emsp; (atomic solo con escritores)
- L: numero de hebras lectoras
- E: numero de hebras escritoras
- K: operaciones por hebra
- dur_lec_us :duracion de cada lectura
- dur_esc_us: duracion de cada escritura
- notraza: desactiva la traza (solo en modo cond)
## Ejemplos:
```
./rw cond escritores 6 2 100 200 500
./rw atomic escritores 6 2 100 200 500
./rw cond escritores 6 2 100 200 500 notraza
```