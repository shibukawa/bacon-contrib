package main

import (
	"database/sql"
	"fmt"
	"os"
	"time"

	_ "github.com/mattn/go-sqlite3"
)

func main() {
	t := time.Now()
	db, err := sql.Open("sqlite3", ":memory:")
	if err != nil {
		panic(err)
	}
	db.SetMaxOpenConns(1)
	must := func(_ sql.Result, err error) {
		if err != nil {
			panic(err)
		}
	}
	must(db.Exec("create table t(a integer, b text)"))
	tx, _ := db.Begin()
	st, _ := tx.Prepare("insert into t values(?, ?)")
	for i := 0; i < 20000; i++ {
		must(st.Exec(i, fmt.Sprint("row", i%97)))
	}
	tx.Commit()
	var n, s int
	var m string
	db.QueryRow("select count(*), sum(a), max(b) from t where b like 'row1%'").Scan(&n, &s, &m)
	fmt.Println(n, s, m)
	fmt.Fprintln(os.Stderr, "took", time.Since(t).Round(time.Millisecond))
}
