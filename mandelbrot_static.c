#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

#define WIDTH 640
#define HEIGHT 480
#define MAX_ITER 255


struct complex {
    double real;
    double imag;
};


int cal_pixel(struct complex c) {
    double z_real = 0, z_imag = 0;
    double z_real2, z_imag2, lengthsq;
    int iter = 0;

    do {
        z_real2 = z_real * z_real;
        z_imag2 = z_imag * z_imag;

        z_imag = 2 * z_real * z_imag + c.imag;
        z_real = z_real2 - z_imag2 + c.real;
        lengthsq = z_real2 + z_imag2;
        iter++;
    } while (iter < MAX_ITER && lengthsq < 4.0);

    return iter;
}


void save_pgm(const char *filename, int image[HEIGHT][WIDTH]) {
    FILE *pgm = fopen(filename, "wb");
    fprintf(pgm, "P2\n");
    fprintf(pgm, "%d %d\n", WIDTH, HEIGHT);
    fprintf(pgm, "255\n");

    for (int i = 0; i < HEIGHT; i++) {
        for (int j = 0; j < WIDTH; j++) {
            fprintf(pgm, "%d ", image[i][j]);
        }
        fprintf(pgm, "\n");
    }
    fclose(pgm);
}

int main(int argc, char *argv[]) {
    int rank, size;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    
    int rows_per_proc = HEIGHT / size;
    int start_row = rank * rows_per_proc;
    int end_row = (rank == size - 1) ? HEIGHT : start_row + rows_per_proc;

    int local_rows = end_row - start_row;

    int *local_data = malloc(local_rows * WIDTH * sizeof(int));

    struct complex c;

    double start = MPI_Wtime();

  
    for (int i = start_row; i < end_row; i++) {
        for (int j = 0; j < WIDTH; j++) {
            c.real = (j - WIDTH / 2.0) * 4.0 / WIDTH;
            c.imag = (i - HEIGHT / 2.0) * 4.0 / HEIGHT;
            local_data[(i - start_row) * WIDTH + j] = cal_pixel(c);
        }
    }

    double end = MPI_Wtime();

    int *final_img = NULL;
    if (rank == 0) {
        final_img = malloc(HEIGHT * WIDTH * sizeof(int));
    }

   
    MPI_Gather(local_data, local_rows * WIDTH, MPI_INT,
               final_img, local_rows * WIDTH, MPI_INT,
               0, MPI_COMM_WORLD);

    if (rank == 0) {
  
        int img2d[HEIGHT][WIDTH];
        for (int i = 0; i < HEIGHT; i++) {
            for (int j = 0; j < WIDTH; j++) {
                img2d[i][j] = final_img[i * WIDTH + j];
            }
        }

        save_pgm("mandelbrot_static.pgm", img2d);
        printf("Static scheduling time: %f seconds\n", end - start);
    }

    free(local_data);
    if (rank == 0) free(final_img);

    MPI_Finalize();
    return 0;
}
