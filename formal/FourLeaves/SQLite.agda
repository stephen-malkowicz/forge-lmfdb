{-# OPTIONS --cubical --safe #-}
module SQLite where

-- A disposable SQLite read model. All records, references, DDL and the
-- serialization function live here or in the imported cubical modules.
-- Only Agda checks proof terms. A row is a locator, never evidence.
open import Core
open import Calendar
open import Numbering using (compactIndex; size)
open import Knowledge
open import Rosetta
open import Practice using (Stage; stages; title; question; answer; guard; source)
open import HashMap using (buckets)
open import Agda.Builtin.Char using (Char)
open import Agda.Builtin.Nat using (div-helper; mod-helper)

private
  infixr 6 _◇_
  _◇_ = _++_
  nat = primShowNat
  escape : List Char → List Char
  escape [] = []
  escape ('\'' ∷ cs) = '\'' ∷ '\'' ∷ escape cs
  escape (c ∷ cs) = c ∷ escape cs
  q : String → String
  q s = "'" ◇ primStringFromList (escape (primStringToList s)) ◇ "'"

  escape-test : q "reader's" ≡ "'reader''s'"
  escape-test = refl

  each : {A : Set} → (Nat → A → String) → Nat → List A → String
  each f i [] = ""
  each f i (x ∷ xs) = f i x ◇ each f (suc i) xs

  schema : String
  schema =
    "PRAGMA foreign_keys=ON; BEGIN; PRAGMA user_version=1;" ◇
    "CREATE TABLE stage(level INTEGER PRIMARY KEY CHECK(level BETWEEN 0 AND 6),"
    ◇ " title TEXT NOT NULL, exercise TEXT NOT NULL, solution TEXT NOT NULL,"
    ◇ " boundary TEXT NOT NULL, theorem TEXT NOT NULL);"
    ◇ "CREATE TABLE lesson(day INTEGER PRIMARY KEY, position INTEGER UNIQUE NOT NULL CHECK(position BETWEEN 1 AND 16),"
    ◇ " leaf INTEGER NOT NULL CHECK(leaf BETWEEN 1 AND 4), cell INTEGER NOT NULL CHECK(cell BETWEEN 1 AND 4),"
    ◇ " incipit TEXT NOT NULL, image TEXT NOT NULL, notion TEXT NOT NULL, anchor TEXT NOT NULL,"
    ◇ " level INTEGER NOT NULL REFERENCES stage(level),"
    ◇ " forward TEXT NOT NULL, contrapositive TEXT NOT NULL, scope TEXT NOT NULL,"
    ◇ " UNIQUE(leaf,cell), CHECK(position=4*(leaf-1)+cell));"
    ◇ "CREATE TABLE dependency(day INTEGER REFERENCES lesson(day), requires INTEGER REFERENCES lesson(day),"
    ◇ " PRIMARY KEY(day,requires), CHECK(requires<day)) WITHOUT ROWID;"
    ◇ "CREATE TABLE hash_map(bucket INTEGER CHECK(bucket BETWEEN 0 AND 4), slot INTEGER CHECK(slot>=0),"
    ◇ " day INTEGER NOT NULL UNIQUE REFERENCES lesson(day), PRIMARY KEY(bucket,slot), CHECK(day%5=bucket)) WITHOUT ROWID;"
    ◇ "CREATE TABLE imprint(title TEXT PRIMARY KEY, content TEXT NOT NULL) WITHOUT ROWID;"
    ◇ "CREATE INDEX lesson_level ON lesson(level,day);"
    ◇ "CREATE INDEX reverse_reading ON dependency(requires,day);"
    ◇ "CREATE INDEX notion_lookup ON lesson(notion);"
    ◇ "CREATE INDEX bucket_lookup ON hash_map(bucket,day);"

  addStage : Nat → Stage → String
  addStage i o = "INSERT INTO stage VALUES(" ◇ nat i ◇ "," ◇ q (title o)
    ◇ "," ◇ q (question o) ◇ "," ◇ q (answer o) ◇ "," ◇ q (guard o) ◇ "," ◇ q (source o) ◇ ");"

  addLesson : Nat → Key → String
  addLesson i k = "INSERT INTO lesson VALUES(" ◇ nat (day k) ◇ "," ◇ nat (suc i)
    ◇ "," ◇ nat (suc (div-helper 0 3 i 3)) ◇ "," ◇ nat (suc (mod-helper 0 3 i 3))
    ◇ "," ◇ q (incipit c) ◇ "," ◇ q (image c) ◇ "," ◇ q (notion c) ◇ "," ◇ q (anchor c)
    ◇ "," ◇ nat (level c) ◇ "," ◇ q (positive c) ◇ "," ◇ q (negativeText c) ◇ "," ◇ q (limit c) ◇ ");"
    where c = gloss k

  addEdges : Nat → Key → String
  addEdges _ k = each (λ _ j → "INSERT INTO dependency VALUES(" ◇ nat (day k)
    ◇ "," ◇ nat (day j) ◇ ");") 0 (requires (gloss k))

  addBucket : Nat → Digit → String
  addBucket _ b = each (λ i k → "INSERT INTO hash_map VALUES(" ◇ nat (digitValue b)
    ◇ "," ◇ nat i ◇ "," ◇ nat (day k) ◇ ");") 0 (buckets b)

  imprint : String → String → String
  imprint label content = "INSERT INTO imprint VALUES(" ◇ q label ◇ "," ◇ q content ◇ ");"

  end : String
  end =
    "CREATE VIEW rosetta AS SELECT l.*,h.bucket AS residue,h.slot,"
    ◇ " printf('Knowledge.lesson k%02d',l.day) AS agda_term,s.theorem AS worked_example"
    ◇ " FROM lesson l JOIN hash_map h USING(day) JOIN stage s USING(level);"
    ◇ "CREATE VIEW printed_square AS SELECT leaf,"
    ◇ " max(CASE WHEN cell=1 THEN residue END) AS a,"
    ◇ " max(CASE WHEN cell=2 THEN residue END) AS b,"
    ◇ " max(CASE WHEN cell=3 THEN residue END) AS c,"
    ◇ " max(CASE WHEN cell=4 THEN residue END) AS d FROM rosetta GROUP BY leaf;"
    ◇ "CREATE VIEW prerequisites AS WITH RECURSIVE walk(day,ancestor) AS ("
    ◇ " SELECT day,requires FROM dependency UNION"
    ◇ " SELECT w.day,d.requires FROM walk w JOIN dependency d ON w.ancestor=d.day)"
    ◇ " SELECT day,ancestor FROM walk; COMMIT;"

sqlite : String
sqlite = schema
  ◇ each addStage 0 (toList stages)
  ◇ each addLesson 0 (toList order)
  ◇ each addEdges 0 (toList order)
  ◇ each addBucket 0 (d0 ∷ d1 ∷ d2 ∷ d3 ∷ d4 ∷ [])
  ◇ imprint "headings" (initials titles)
  ◇ imprint "instruction" (initials (mapVec (λ k → incipit (gloss k)) order))
  ◇ imprint "tickets" (nat (size 16))
  ◇ imprint "ordinal" (nat (compactIndex square))
  ◇ imprint "determinant" (showSigned (det4 (mapVec clock register)))
  ◇ end
  where
  open import Agda.Builtin.Int using (Int; negsuc; pos)
  showSigned : Int → String
  showSigned (negsuc n) = "-" ◇ nat (suc n)
  showSigned (pos n) = nat n
