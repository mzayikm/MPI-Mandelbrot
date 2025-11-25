#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

#define WIDTH 640
#define HEIGHT 480
#define MAX_ITER 255
#define BLOCK_SIZE 5  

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
    MPI_Status status;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    double start = MPI_Wtime();

    if (rank == 0) {
  
        int img[HEIGHT][WIDTH];
        int next_row = 0;
        int workers = size - 1;

        
        for (int w = 1; w <= workers; w++) {
            MPI_Send(&next_row, 1, MPI_INT, w, 0, MPI_COMM_WORLD);
            next_row += BLOCK_SIZE;
        }

        
        while (next_row < HEIGHT) {
            int row_index;
            MPI_Recv(&row_index, 1, MPI_INT, MPI_ANY_SOURCE, 1, MPI_COMM_WORLD, &status);

            
            MPI_Recv(&img[row_index], BLOCK_SIZE * WIDTH, MPI_INT,
                     status.MPI_SOURCE, 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE);


            MPI_Send(&next_row, 1, MPI_INT, status.MPI_SOURCE, 0, MPI_COMM_WORLD);
            next_row += BLOCK_SIZE;
        }

        
        for (int w = 1; w <= workers; w++) {
            int row_index;
            MPI_Recv(&row_index, 1, MPI_INT, w, 1, MPI_COMM_WORLD, &status);

            MPI_Recv(&img[row_index], BLOCK_SIZE * WIDTH, MPI_INT,
                     w, 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

           
            int stop = -1;
            MPI_Send(&stop, 1, MPI_INT, w, 0, MPI_COMM_WORLD);
        }

        double end = MPI_Wtime();
        save_pgm("mandelbrot_dynamic.pgm", img);
        printf("Dynamic scheduling time: %f seconds\n", end - start);
    }

    else {
       
        struct complex c;
        int row_start;

        while (1) {
            MPI_Recv(&row_start, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, &status);

            if (row_start == -1) break;  

            int buffer[BLOCK_SIZE][WIDTH];

           
            for (int i = 0; i < BLOCK_SIZE; i++) {
                int r = row_start + i;
                if (r >= HEIGHT) break;

                for (int j = 0; j < WIDTH; j++) {
                    c.real = (j - WIDTH / 2.0) * 4.0 / WIDTH;
                    c.imag = (r - HEIGHT / 2.0) * 4.0 / HEIGHT;
                    buffer[i][j] = cal_pixel(c);
                }
            }

            
            MPI_Send(&row_start, 1, MPI_INT, 0, 1, MPI_COMM_WORLD);
            MPI_Send(buffer, BLOCK_SIZE * WIDTH, MPI_INT, 0, 2, MPI_COMM_WORLD);
        }
    }

    MPI_Finalize();
    return 0;
}
