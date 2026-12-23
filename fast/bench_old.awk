BEGIN {
 print "#include <sys/resource.h>"
 print "#include <time.h>"
 print "static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+1.e-9*t.tv_nsec;}"
 print "static double start_time,graph_time,pop_time,audit_time,matrix_time,shuffle_time,export_time,then;"
}
/^ graph\(\);/ {
 print " start_time=now();graph();graph_time=now()-start_time;"
 next
}
/^  populate\(B,cross\)/ {
 print "  then=now();"$0"pop_time+=now()-then;"
 next
}
/^  matrix\(labels/ {
 print "  then=now();matrix(labels,obs,1);matrix_time+=now()-then;"
 print "  if(B==9||B==12){then=now();audit();audit_time+=now()-then;}"
 print "  then=now();"
 next
}
/ENSURE\(fclose\(f\)==0/ {print $0"export_time+=now()-then;";next}
/shuffle\(\);unsigned x/ {
 print "   then=now();shuffle();shuffle_time+=now()-then;"
 print "   then=now();unsigned x[10];matrix(perm,x,0);matrix_time+=now()-then;"
 next
}
/clearbuf\(ref,P/ {
 print
 print " struct rusage ru;getrusage(RUSAGE_SELF,&ru);"
 print " fprintf(stderr, \"{\\\"name\\\":\\\"align_original\\\",\\\"wall_s\\\":%.6f,\\\"graph_s\\\":%.6f,\\\"population_s\\\":%.6f,\\\"audit_s\\\":%.6f,\\\"shuffle_s\\\":%.6f,\\\"matrix_s\\\":%.6f,\\\"export_s\\\":%.6f,\\\"maxrss_kib\\\":%ld,\\\"minor\\\":%ld,\\\"major\\\":%ld}\\n\",now()-start_time,graph_time,pop_time,audit_time,shuffle_time,matrix_time,export_time,ru.ru_maxrss,ru.ru_minflt,ru.ru_majflt);"
 next
}
{print}
