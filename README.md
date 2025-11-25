# MPI Mandelbrot Set (Static & Dynamic Scheduling)

This project computes the Mandelbrot set using MPI.  
Two parallel versions are included:

- `mandelbrot_static.c` → static row-block scheduling  
- `mandelbrot_dynamic.c` → dynamic master–worker scheduling

## Compile

mpicc mandelbrot_static.c -o mandel_static
mpicc mandelbrot_dynamic.c -o mandel_dynamic

## Run

Static:
mpirun -np 8 ./mandel_static

Dynamic:
mpirun -np 8 ./mandel_dynamic

## Output

Both versions generate PGM images:
- `mandelbrot_static.pgm`
- `mandelbrot_dynamic.pgm`


## Notes
- Dynamic scheduling uses small block sizes for better load balancing.
- Static scheduling is simpler but less balanced.
