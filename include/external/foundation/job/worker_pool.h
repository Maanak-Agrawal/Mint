#include "job/job.h"

void mint_worker_pool_init();
void mint_worker_pool_shutdown();
void mint_worker_pool_submit(Mint_Job job, u8 priority);
void mint_worker_pool_wait();
