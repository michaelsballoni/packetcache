using packetcache;
using System.Text;

if (args.Length < 4)
{
    Console.WriteLine("Usage: packetstress <server> <ttl second> <# threads> <test length seconds> <dir to consume>");
    return;
}

string server = args[0];

int cache_ttl_seconds;
if (!int.TryParse(args[1], out cache_ttl_seconds))
{
    Console.WriteLine("Invalid number of threads");
    return;
}

int thread_count;
if (!int.TryParse(args[2], out thread_count))
{
    Console.WriteLine("Invalid number of threads");
    return;
}

int seconds_to_run_for;
if (!int.TryParse(args[3], out seconds_to_run_for))
{
    Console.WriteLine("Invalid seconds to run for");
    return;
}

string path_to_consume = args[4];

Console.Write("Getting subdirectories... ");
string[] sub_dirs = Directory.GetDirectories(path_to_consume, "*", SearchOption.AllDirectories);
Console.WriteLine("Subdirectory Count: " + sub_dirs.Length);

Console.Write("Processing subdirectories... ");
var dir_files = new Dictionary<string, string>(sub_dirs.Length);
StringBuilder sb = new StringBuilder();
foreach (string cur_dir in sub_dirs)
{
    string[] cur_dir_files = Directory.GetFiles(cur_dir, "*", SearchOption.TopDirectoryOnly);
    if (cur_dir_files.Length == 0)
        continue;

    string key = Path.GetFileName(cur_dir);

    sb.Clear();
    foreach (string fname in cur_dir_files.Select(path => Path.GetFileName(path)))
    {
        if (fname.Length + 1 + sb.Length + key.Length >= 500)
            break;
        else
            sb.Append(fname + "\n");
    }
    dir_files[key] = sb.ToString();
}
var dir_names = dir_files.Keys.ToArray();
Console.WriteLine("Dirs With Dirs: " + dir_names.Length);

#if DEBUG
Console.WriteLine("DEBUG ONLY Dir Test Data:");
foreach (string k in dir_files.Keys)
    Console.WriteLine(k + ":\n" + dir_files[k] + "\n");
Console.WriteLine();
#endif

int hits = 0;
int misses = 0;

var tasks = new Task[thread_count];
for (int t = 1; t <= thread_count; ++t)
    tasks[t - 1] = Task.Run(async () => await ProcessDictAsync());
Task.WaitAll(tasks);

int total_ops = hits + misses;
Console.WriteLine($"ops: {total_ops}: hits: {hits} v misses: {misses} - {(int)(100.0 * (double)hits / total_ops)}% hits - {total_ops / seconds_to_run_for} ops/s");

async Task ProcessDictAsync()
{
    var cache = new PacketCacheClient(server, 9914);

    DateTime start_time = DateTime.UtcNow;
    while (true)
    {
        string dir_name = dir_names[Random.Shared.Next(0, dir_names.Length - 1)];
        string? gotten_filenames = await cache.GetAsync(dir_name);
        if (gotten_filenames == null)
        {
            Interlocked.Increment(ref misses);
            gotten_filenames = dir_files[dir_name];
            await cache.SetAsync(dir_name, gotten_filenames, cache_ttl_seconds);
        }
        else
        {
            Interlocked.Increment(ref hits);
            string actual_filenames = dir_files[dir_name];
            if (gotten_filenames != actual_filenames)
            {
                Console.WriteLine($"Cache get-put mismatch:\ngot:\n{gotten_filenames}\nshould be:\n{actual_filenames}");
                Environment.Exit(1);
            }
        }

        if ((DateTime.UtcNow - start_time).TotalSeconds >= seconds_to_run_for)
            break;
    }
}
