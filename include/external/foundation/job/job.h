#pragma once
#include "core/types.h"
#include "platform/thread.h"

typedef Mint_Thread_Fn Jobfn;
typedef struct
{
    Jobfn job;
    void* data;
} Mint_Job;

#define MINT_JOB_PRIORITY_NORMAL   128
#define MINT_JOB_PRIORITY_HIGH     0
#define MINT_JOB_PRIORITY_LOW      255


/*
 * Creates a usable Mint_Job.
 * If auto_queue is true, then the job will be auto-queued, with the priority "normal" (defined as 128)
 */
Mint_Job mint_job_create(Jobfn job, void* data, b8 auto_queue);
void mint_queue_job(Mint_Job job, u8 priority);
