# For busybox sh: a loop in the shell, and programs of busybox in pipes, on
# files in /tmp. $1 is the number of lines.
bb=/t/bin/busybox-musl
n=${1:-20000}
cd /tmp
i=0; s=0
while [ $i -lt $n ]; do i=$((i+1)); s=$((s+i%7)); done
echo loop $i $s
$bb seq 1 $n > f
$bb gzip -c < f > f.gz # from a pipe: no time in the header
$bb gunzip -c f.gz | $bb md5sum
$bb bzip2 -c f | $bb bunzip2 -c | $bb md5sum
$bb sort -r f | $bb head -3 | $bb tr '\n' ' '; echo
$bb awk '{ s += $1 * 2 } END { print "awk", s }' f
$bb sed -n 's/^\(1\)\(2*\)$/x\1\2/p' f | $bb wc -l
$bb md5sum f.gz | $bb cut -c1-8
$bb rm f f.gz
