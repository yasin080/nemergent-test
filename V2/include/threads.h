#pragma once

#include <stdint.h>
#include "data.h"

//numbers a thread keeps in its own arrays before adding them to a list
#define BATCH_SIZE 4096

int	start_threads(t_data *data, uint64_t seed, const char **failed);
