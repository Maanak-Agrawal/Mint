#include "job/job.h"
#include "job/worker_pool.h"

Mint_Job mint_job_create(Jobfn job, void* data, b8 auto_queue)
{
    Mint_Job mj =  (Mint_Job){
        .job = job,
        .data = data
    };
    mint_worker_pool_submit(mj, MINT_JOB_PRIORITY_NORMAL);
    return mj;
}

