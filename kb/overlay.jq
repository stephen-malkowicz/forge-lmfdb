def sha: type == "string" and test("^[0-9a-f]{64}\\z");
def real: type == "number" and isfinite and (isnan | not);
def nat: real and . >= 0 and . <= 9007199254740991 and . == floor;
def i32: real and . > -2147483648 and . <= 2147483647 and . == floor;
def row:
  input_line_number as $line
  | fromjson
  | if (type == "object"
        and (.degree | i32 and . > 0)
        and (.degree as $d | .label | type == "string" and length <= 512
            and startswith("\($d)-") and test("^[0-9]+-[a-zA-Z0-9._-]+\\z"))
        and (.label | startswith("1-control-") | not)
        and (.Lhash == null or (.Lhash | type == "string"))
        and (.conductor | type == "string" and test("^[1-9][0-9]*\\z"))
        and (.order_of_vanishing | . == null or (i32 and . >= 0))
        and (.motivic_weight | . == null or i32)
        and all((.rational, .self_dual, .primitive); . == null or type == "boolean")
        and (.page_sha256 | sha) and (.image_sha256 | sha)
        and (.page_row | nat and . < 100) and (.zero_count | nat) and (.coeff_count | nat)
        and (if .zero_count==0 then .z1==null else (.z1|real and .+0 > 0) end))
    then {label, Lhash, degree, conductor, order_of_vanishing, motivic_weight,
          self_dual, rational, primitive, z1_binary64: .z1, zero_count, coeff_count,
          page_sha256, page_row, image_sha256, export_line: $line,
          url: ("https://www.lmfdb.org/L/data/" + (.label | @uri))}
    else error("invalid export at line \($line)") end;

# Join only the referenced metadata, never the task statuses or evidence.
def join_sources:
  .sources.PC.verified = ($pc != [])
  | .sources.DB64.verified = ($db != "")
  | if .sources.PC.verified then
      if ($pc[0].schema != .sources.PC.schema or $pc[0].namespace != "PC"
          or $pc[0].index.content_sha256 != .sources.PC.content_sha256)
      then error("unexpected Pincer version") else . end
      | .anchors |= with_entries(if .key | startswith("PC.") then
          .key[3:] as $id
          | ($pc[0].tasks[.value.pointer | split("/")[2] | tonumber]) as $task
          | if $task.id == $id then .value.title = $task.title
            | .value.head = $pc[0].index.heads[$id]
            else error("missing Pincer task \($id)") end
        else . end)
    else . end
  | if .sources.DB64.verified then
      ($db | split("\n")) as $lines
      | .anchors |= with_entries(if .key | startswith("DB64.") then
          .key[5:] as $id
          | if ($lines[.value.line-1] | startswith("\"\($id)\","))
            then . else error("missing DB64 lane \($id)") end
        else . end)
    else . end;

# Recompute the reported probabilities and bit units from integer counts.
# Ranks still require an engine replay. Null is distinct from zero.
def close_to($x): if $x == null then . == null else real and . >= 0 and ((. - $x)|fabs) <= 1e-10 end;
def bits($n): map(select(. > 0) | (. / $n) as $p | -$p * ($p | log2)) | add;
def measures:
  .used as $n
  | [.counts[][] | select(. > 0)] as $cells
  | ($cells | map(. * (. - 1) / 2) | add // 0) as $pairs
  | ($cells | bits($n)) as $joint
  | (.counts | map(add) | bits($n)) as $hp
  | (.counts | transpose | map(add) | bits($n)) as $hq
  | .support_cells == ($cells | length) and .collision_pairs == $pairs
    and (.collision_probability | close_to(if $n<2 then null else 2*$pairs/($n*($n-1)) end))
    and (.entropy_joint_bits | close_to($joint))
    and (.entropy_p_bits | close_to($hp)) and (.entropy_q_bits | close_to($hq))
    and (.mutual_information_bits | close_to(if $n==0 then null else $hp+$hq-$joint end));

def attach_probe:
  .snapshot as $s
  | if $probe_sha == "" then .
    elif ($probe | length) != 1 or ($probe_sha | sha | not) then error("invalid probe file")
    elif $probe[0].image_sha256 != $s.image_sha256 or $probe[0].rows != $s.row_count
      then error("probe and export refer to different images or row counts")
    elif (reduce .records[].rational as $flag ({no:0, unknown:0};
            if $flag == false then .no += 1 elif $flag == null then .unknown += 1 else . end)
          | .no != $probe[0].nonrational or .unknown != $probe[0].rational_unknown)
      then error("probe and export disagree on rationality")
    elif ($probe[0] |
      .modulus as $m
      | [.used,.nonrational,.rational_unknown,.missing_p_only,.missing_q_only,.missing_both] as $classes
      | ($m | nat and . >= 2 and . <= 64)
        and .p != .q and all((.p, .q); nat and . >= 2 and . <= 4294967295)
        and (.used as $n | all((.rank_f2,.rank_f3); nat and . <= $m and . <= $n and ((.==0) == ($n==0))))
        and ($classes | all(.[]; nat) and add == $s.row_count)
        and (.counts | type == "array" and length == $m and
             all(.[]; type == "array" and length == $m and all(.[]; nat)))
        and ([.counts[][]] | add) == .used and measures)
    then .experiment = {
      id: ("sha256:" + $probe_sha), snapshot: $s.id,
      result: ($probe[0] | {p, q, modulus, rows, used, nonrational, rational_unknown,
        missing_p_only, missing_q_only, missing_both, weight_min, weight_max, weight_missing,
        mixed_weights, counts, support_cells, rank_f2, rank_f3, collision_pairs,
        collision_probability, entropy_p_bits, entropy_q_bits, entropy_joint_bits,
        mutual_information_bits})
    }
    else error("probe sample and matrix counts do not reconcile") end;

($refs[0] | join_sources) as $catalog
| reduce (inputs | row) as $r ({records:{}, seen:{}};
    ("LMFDB.lfunc_lfunctions:" + $r.label) as $key
    | "\($r.page_sha256)/\($r.page_row + 0)" as $loc
    | .image //= $r.image_sha256
    | if .image != $r.image_sha256 then error("mixed images")
      elif .records[$key] != null then error("duplicate label")
      elif .seen[$loc] then error("duplicate source row")
      else .records[$key] = ($r | del(.image_sha256)) | .seen[$loc] = true end)
| del(.seen)
| (.records | length) as $n
| if ($digest | sha | not) or $n == 0 then error("missing export") else . end
| ("sha256:" + $digest) as $id
| $catalog + {
    schema: "forge-lmfdb-overlay/1", scope: "navigation-only",
    snapshot: {id: $id, image_sha256: .image, row_count: $n},
    records: .records,
    links: [$catalog.anchors | keys[] | {source: $id, target: ., relation: "audit-reference"}],
    index: {backlinks: ($catalog.anchors | map_values([$id]))}
  }
| attach_probe
