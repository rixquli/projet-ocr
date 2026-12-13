#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <string.h>
#include "csv.h"
#include "config.h"
#include "ocr.h"

// Data directory at the root, seen from stigant-app/core
#define DATA "../../data/"
#define WEIGHTS DATA "weights.bin"

int main(void)
{
    const char *train_files[] = {
        DATA "train/example_train.csv",
        DATA "_train/chars74k_train.csv",
        DATA "_train/digital_letters.csv",
        DATA "_train/digital_letters_alt.csv",
        DATA "_train/fonts_train.csv",
        DATA "_train/tmnist_train.csv",
        DATA "_train/fonts_test.csv",
        DATA "_train/chars74k_test.csv",
        DATA "_train/tmnist_test.csv",
    };
    const char *test_files[] = {DATA "_train/test_26_lettres.csv"};

    srand((unsigned)time(NULL));
    FILE *file = fopen(WEIGHTS, "rb");
    if (file)
    {
        fclose(file);
        init_ocr(WEIGHTS);

        test_dataset = load_dataset_from_batch_csv(
            test_files, sizeof(test_files) / sizeof(test_files[0]));
        test();
        free_random_sample_index();
        free_dataset(test_dataset);
    }
    else
    {
        printf("Training the neural network...\n");

        training_dataset = load_dataset_from_batch_csv(
            train_files, sizeof(train_files) / sizeof(train_files[0]));
        test_dataset = load_dataset_from_batch_csv(
            test_files, sizeof(test_files) / sizeof(test_files[0]));
        initialize_weights();
        train();
        save_weights(WEIGHTS);
        test();
        free_random_sample_index();
        free_dataset(training_dataset);
        free_dataset(test_dataset);
    }

    return 0;
}
