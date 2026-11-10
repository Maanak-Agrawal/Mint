#include "core/logger.h"
#include "core/memory.h"
#include "core/memory_context.h"
#include "job/worker_pool.h"
#include "core/types.h"
#include "job/job.h"
#include "platform/thread.h"
#include "data_structures/buffer.h"

typedef struct Queue_Entry Queue_Entry;

struct Queue_Entry
{
    Queue_Entry* next;
    Queue_Entry* prev;

    // buffer
    Mint_Job* jobs;

    // the priority represented by this queue
    u64 priority;
};

typedef struct
{
    // LL
    Queue_Entry* entries;

    // This is the entry that worker threads should grab from; submit will add to it (adjust left only), and then we will also want our threads to update it as needed (null or move right only).
    Queue_Entry* left_most;

    Mint_Mutex lock;

    // whether or not there are any threads working currently
    Mint_Cond idle;

    // whether or not there are jobs available for threads to process
    Mint_Cond jobs_available;

    // Static array of worker threads (represented as a buffer internally; though only 1 allocation occurs)
    Mint_Thread** workers;

    u64 total_processed_jobs;
    u64 total_processing_jobs;
    u64 total_available_jobs;
    b8 stopping;
} Queue;

#ifndef MINT_WORKER_POOL_FREELIST
#define MINT_WORKER_POOL_FREELIST memory_context.persistent_heap
#endif

static Queue queue;
static b8 initialized;

static Queue_Entry* create_entry(Queue_Entry* left, Queue_Entry* right, u64 priority)
{
    Queue_Entry* e = (Queue_Entry*)freelist_alloc(MINT_WORKER_POOL_FREELIST, sizeof(Queue_Entry), alignof(Queue_Entry), MINT_ALLOCATION_NONE);
    buffer_create(e->jobs, MINT_WORKER_POOL_FREELIST);
    e->next = right;
    e->prev = left;
    e->priority = priority;
    return e;
}

// worker thread loop:
void worker_func(void* unused)
{
    (void)(unused);
    while (true)
    {
        mutex_lock(&queue.lock);
        // wait for job:
        while (queue.total_available_jobs == 0 && !queue.stopping)
        {
            cond_wait(&queue.jobs_available, &queue.lock);
        }
        if (queue.stopping && queue.total_available_jobs == 0)
        {
            mutex_unlock(&queue.lock);
            return;
        }
        queue.total_available_jobs--;
        queue.total_processing_jobs++;

        // get left-most job
        Queue_Entry* head = queue.left_most;
        Mint_Job job = head->jobs[0];
        buffer_remove(head->jobs, 0);
        if (buffer_length(head->jobs) == 0)
        {
            // find first entry with jobs.
            while (head->next != NULL && buffer_length(head->jobs) == 0)
            {
                head = head->next;
            }
        }
        queue.left_most = head;

        mutex_unlock(&queue.lock);
        job.job(job.data);
        mutex_lock(&queue.lock);

        queue.total_processing_jobs--;
        queue.total_processed_jobs++;
        if (queue.total_available_jobs == 0 && queue.total_processing_jobs == 0)
        {
            cond_broadcast(&queue.idle);
        }
        mutex_unlock(&queue.lock);
    }
}

void mint_worker_pool_init()
{
    ENGINE_ASSERT(!initialized, "worker_pool (jobs) already initialized");
    initialized = true;
    queue = (Queue){0};
    queue.entries = create_entry(NULL, NULL, MINT_JOB_PRIORITY_NORMAL);
    queue.left_most = &queue.entries[0];
    mutex_init(&queue.lock);
    cond_init(&queue.idle);
    cond_init(&queue.jobs_available);
    buffer_create(queue.workers, MINT_WORKER_POOL_FREELIST);

    u64 worker_count = 4;
    buffer_reserve(queue.workers, worker_count);
    for (u64 i = 0; i < worker_count; i++)
    {
        Mint_Thread* worker = thread_create(worker_func, NULL);
        buffer_push(queue.workers, worker);
    }
}

void mint_worker_pool_shutdown()
{
    mutex_lock(&queue.lock);
    queue.stopping = true;
    cond_broadcast(&queue.jobs_available);
    mutex_unlock(&queue.lock);

    // let all jobs finish before beginning cleanup
    mint_worker_pool_wait();

    // free all the threads
    for (u64 i = 0; i < buffer_length(queue.workers); i++)
    {
        thread_join(queue.workers[i]);
        thread_destroy(queue.workers[i]);
    }
    buffer_destroy(queue.workers);
    ENGINE_TRACE("Jobs Processed = %u, freelist_backing=%p", queue.total_processed_jobs, MINT_WORKER_POOL_FREELIST);

    // Free all "queue" data structure stuff
    Queue_Entry* cur = &queue.entries[0];
    do {
        Queue_Entry* temp = cur->next;
        buffer_destroy(cur->jobs);
        freelist_free(MINT_WORKER_POOL_FREELIST, (b8*)(cur));
        cur = temp;
    } while (cur != NULL);

    mutex_destroy(&queue.lock);
    cond_destroy(&queue.idle);
    cond_destroy(&queue.jobs_available);

    initialized = false;
}

void mint_worker_pool_submit(Mint_Job job, u8 priority)
{
    mutex_lock(&queue.lock);

    Queue_Entry* cur = queue.entries;
    while (cur != NULL)
    {
        if (cur->priority == priority)
        {
            // add:
            buffer_push(cur->jobs, job);
            if (cur->priority < queue.left_most->priority)
            {
                queue.left_most = cur;
            }
            break;
        }

        // check if we need to move right, or if we need to create.
        if (cur->priority < priority)
        {
            if (!cur->next)
            {
                cur->next = create_entry(cur, NULL, priority);
            }
            cur = cur->next;
        }
        else if (cur->priority > priority)
        {
            // we know we want to insert before this.
            Queue_Entry* prev = (cur->prev != NULL) ? cur->prev : NULL;
            Queue_Entry* new = create_entry(prev, cur,  priority);
            cur->prev = new;
            if (prev)
            {
                prev->next = new;
            }
            else 
            {
                queue.left_most = new;
                queue.entries = new;
            }
            cur = new;
        }
    }
    if (buffer_length(queue.left_most->jobs) == 0 || cur->priority < queue.left_most->priority)
    {
        queue.left_most = cur;
    }

    queue.total_available_jobs++;
    cond_signal(&queue.jobs_available);
    mutex_unlock(&queue.lock);
}

void mint_worker_pool_wait()
{
    mutex_lock(&queue.lock);
    while (queue.total_available_jobs > 0 || queue.total_processing_jobs > 0)
    {
        cond_wait(&queue.idle, &queue.lock);
    }
    mutex_unlock(&queue.lock);
}
