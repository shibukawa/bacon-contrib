-- For sqlite3: inserts, an index, joins, aggregates.
create table t(id integer primary key, a int, b text);
with recursive c(x) as (select 1 union all select x+1 from c where x < 20000)
insert into t select x, (x*7919) % 1000, printf('row-%d-%x', x, x*x) from c;
create index ta on t(a);
select count(*), sum(a), min(b), max(b) from t;
select a, count(*) from t group by a order by count(*) desc, a limit 3;
select count(*) from t t1 join t t2 on t1.a = t2.a where t1.id < 200;
select length(group_concat(b)) from (select b from t order by b desc limit 5000);
