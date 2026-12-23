# Slurp ONE monitor file. Tick counts are cumulative and quantized.
def lastvalue: if .<0 then null else . end;
if .[0].event!="begin" or .[-1].event!="run" or
   .[0].pid!=.[-1].pid or .[0].start_ns!=.[-1].start_ns or
   length!=2+.[-1].thread_samples or
   any(.[1:-1][]; .event!="sample")
then error("incomplete or mixed monitor log")
else .
end |
.[0] as $b | .[-1] as $r |
{
 label:$r.label,
 code:$r.code,
 wall_ms:($r.wall_ns/1e6),
 cpu_ms:(($r.user_us+$r.sys_us)/1000),
 average_cores:(($r.user_us+$r.sys_us)*1000/$r.wall_ns),
 monitor_cpu_ms:($r.monitor_cpu_ns/1e6),
 monitor_cpu_pct_one_core:(100*$r.monitor_cpu_ns/$r.wall_ns),
 peak_rss_kib:$r.rss_kib,
 sampled_peak_rss_bytes:([.[]|.rss_bytes?|select(.!=null and .>=0)] | max),
 read_bytes:($r.read_bytes|lastvalue),write_bytes:($r.write_bytes|lastvalue),
 rchar:($r.rchar|lastvalue),wchar:($r.wchar|lastvalue),
 voluntary:$r.voluntary,involuntary:$r.involuntary,
 minor_faults:$r.minor,major_faults:$r.major,
 interval_ms:$b.period_ms,samples:$r.thread_samples,skips:$r.skipped,
 proc_errors:$r.proc_errors,
 thread_peak_seen:($r.threads_seen|lastvalue),
 pmu:$r.pmu,
 task_cpu:([.[] | select(.event=="sample")
    | .elapsed_ns as $at | .tasks[]? | .+{at:$at}]
    | group_by([.tid,.born_ticks])
    | map({tid:.[0].tid,samples:length,
           observed_through_ms:(.[-1].at/1e6),
           cpu_ms:((.[-1].uticks+.[-1].sticks)*1000/$b.tick_hz),
           last_cpu:.[-1].cpu,
           voluntary:(.[-1].voluntary|lastvalue),
           involuntary:(.[-1].involuntary|lastvalue)}))
}
