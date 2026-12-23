def mid: sort | if length%2==1 then .[length/2|floor] else (.[length/2-1]+.[length/2])/2 end;
def dist: {n:length,min:min,median:mid,max:max};
. as $all |
{host:.[0],
 runs: ([.[]|select(.event=="run")]|group_by(.label)|map({key:.[0].label,value:
   {ms:([.[].wall_ns/1e6]|dist),rss_kib:([.[].rss_kib]|mid),cpu_ms:([.[]|(.user_us+.sys_us)/1000]|mid),major:([.[].major]|max)}})|from_entries),
 phases: ([$all[]|select(.event=="run")|{key:(.pid|tostring),value:.label}]|from_entries as $labels|
   [$all[]|select(.event=="phase")|.label=$labels[(.pid|tostring)]] | group_by([.label,.phase]) |
   map({label:.[0].label,phase:.[0].phase,calls:.[0].calls,ms:([.[].ns/1e6]|dist)})|sort_by(-.ms.median))}
