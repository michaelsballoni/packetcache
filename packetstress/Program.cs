using packetcache;
using System.Globalization;

if (args.Length < 6)
{
    Console.WriteLine("Usage: packetstress <server> <ttl second> <# threads> <test length seconds> <test set> <reps per key>");
    return;
}

string server = args[0];

int cache_ttl_seconds;
if (!int.TryParse(args[1], out cache_ttl_seconds) || cache_ttl_seconds <= 0)
{
    Console.WriteLine("Invalid number of threads");
    return;
}

int thread_count;
if (!int.TryParse(args[2], out thread_count) || thread_count <= 0)
{
    Console.WriteLine("Invalid number of threads");
    return;
}

int seconds_to_run_for;
if (!int.TryParse(args[3], out seconds_to_run_for) || seconds_to_run_for <= 0)
{
    Console.WriteLine("Invalid seconds to run for");
    return;
}

int test_set_count;
if (!int.TryParse(args[4], out test_set_count) || test_set_count <= 0)
{
    Console.WriteLine("Invalid test set count");
    return;
}

int reps_per_key;
if (!int.TryParse(args[5], out reps_per_key) || reps_per_key <= 0)
{
    Console.WriteLine("Invalid reps per key count");
    return;
}

Dictionary<string, string> test_set = new Dictionary<string, string>(test_set_count);
Random g_rnd = new Random(0);
for (int t = 1; t <= test_set_count; ++t)
    test_set[$"{g_rnd.Next()}"] = g_rnd.GetHexString(1 + (g_rnd.Next() % 256), true);
string[] test_keys = test_set.Keys.ToArray();

#if DEBUG
Console.WriteLine("DEBUG ONLY Test Data:");
foreach (var kvp in test_set)
    Console.WriteLine($"{kvp.Key}: {kvp.Value}\n");
Console.WriteLine();
#endif

int hits = 0;
int misses = 0;

var tasks = new Task[thread_count];
for (int t = 1; t <= thread_count; ++t)
    tasks[t - 1] = Task.Run(async () => await ProcessTestSetAsync());
Task.WaitAll(tasks);

int total_ops = hits + misses;
if (total_ops == 0)
    Console.WriteLine("That's strange, no hits or misses...");
else
    Console.WriteLine($"ops: {total_ops}: hits: {hits} v misses: {misses} - {(int)(100.0 * (double)hits / total_ops)}% hits - {total_ops / seconds_to_run_for} ops/s");

async Task ProcessTestSetAsync()
{
    var cache = new PacketCacheClient(server, 9914);
    Random rnd = new Random();

    DateTime start_time = DateTime.UtcNow;
    while (true)
    {
        string key = test_keys[rnd.Next() % test_keys.Length];
        for (int reps = 1; reps <= reps_per_key; ++reps)
        {
            string? gotten_val = await cache.GetAsync(key);
            if (gotten_val == null)
            {
                Interlocked.Increment(ref misses);
                await cache.SetAsync(key, test_set[key], cache_ttl_seconds);
            }
            else
            {
                Interlocked.Increment(ref hits);
                string actual_val = test_set[key];
                if (gotten_val != actual_val)
                {
                    Console.WriteLine($"Cache get-put mismatch:\ngot:\n{gotten_val}\nshould be:\n{actual_val}");
                    Environment.Exit(1);
                }
            }

            if ((DateTime.UtcNow - start_time).TotalSeconds >= seconds_to_run_for)
                return;
        }
    }
}
