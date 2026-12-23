#!/usr/bin/env bash
#
# test.sh: pa3.c를 빌드하고 testcases.txt의 테스트케이스를 채점한다.
#
#   bash test.sh          전체 테스트
#   bash test.sh 3        3번만
#
# 테스트케이스는 testcases.txt에 추가한다. 빈 줄로 테스트케이스를 구분한다.
# 정답은 이 스크립트가 명령을 보고 계산하므로 따로 적지 않는다.

TARGET=pa3
SOURCE=pa3.c
CASES=testcases.txt
TIME_LIMIT=10	# 초

cd "$(dirname "$0")" || exit 1

only=${1:-}
if (($# > 1)) || [[ $only == *[!0-9]* ]]; then
	echo "사용법: bash test.sh [테스트 번호]"
	exit 1
fi
if [[ ! -f $CASES ]]; then
	echo "$CASES 파일이 없습니다."
	exit 1
fi

if [[ -t 1 ]]; then
	RED=$'\e[31m' GREEN=$'\e[32m' RESET=$'\e[0m'
else
	RED="" GREEN="" RESET=""
fi

tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT

# 테스트케이스마다 입력(번호.in)과 정답(번호.ans)을 만들고 "번호 첫줄 끝줄"을 출력한다
split_cases() {
	LC_ALL=C awk -v dir="$tmp" -v file="$CASES" '
	function finish() {
		if (!open) return
		close(in_file); close(ans_file)
		print n, first, last
		open = 0
	}
	function bad(why) {
		printf "%s %d번째 줄: %s: %s\n", file, NR, why, $0 > (dir "/bad")
		failed = 1
		exit
	}
	function number(s, min, max) { return s ~ /^-?[0-9]+$/ && s + 0 >= min && s + 0 <= max }

	NR == 1 { sub(/^\357\273\277/, "") }
	{ gsub(/\r/, ""); gsub(/^[ \t]+|[ \t]+$/, "") }
	$0 == "" { finish(); next }

	!open {
		open = 1; n++; first = NR
		in_file = dir "/" n ".in"; ans_file = dir "/" n ".ans"
		printf "" > ans_file
		front = 1; rear = 0	# enqueue로 넣은 값
		count = 0; sum = 0	# 큐에 있는 값의 개수와 합
		many = 0		# produce로 넣은 값이 있으면 1
	}
	{ last = NR; print > in_file }

	$1 == "enqueue" {
		if (NF != 2 || !number($2, -1000000, 1000000)) bad("-1000000부터 1000000까지의 숫자가 하나 필요합니다")
		queue[++rear] = $2 + 0
		count++; sum += $2
		next
	}
	$1 == "produce" || $1 == "consume" || $1 == "run" || $1 == "runflush" {
		threads = ($1 ~ /^run/) ? 2 : 1
		if (NF != 1 + threads + ($1 != "consume")) bad("인자의 개수가 맞지 않습니다")
		for (i = 2; i <= 1 + threads; i++)
			if (!number($i, 1, 8)) bad("스레드는 1개부터 8개까지입니다")
		if ($1 != "consume") {
			if (!number($NF, 1, 100000)) bad("개수는 1부터 100000까지입니다")
			total = $2 * $NF
			count += total; sum += total * (total + 1) / 2
			many = 1
		}
		if ($1 != "produce") {
			printf "%s: %.0f %.0f\n", $1, count, sum > ans_file
			front = 1; rear = 0; count = 0; sum = 0; many = 0
		}
		next
	}
	$1 !~ /^(dequeue|flush|count)$/ || NF != 1 { bad("잘못된 명령입니다") }
	$1 == "count" { printf "count: %.0f %.0f\n", count, count > ans_file; next }
	many { bad("produce로 넣은 값은 순서가 정해지지 않으므로 consume으로 먼저 비워야 합니다") }
	$1 == "dequeue" {
		if (front <= rear) {
			count--; sum -= queue[front]
			print "dequeue: " queue[front++] > ans_file
		} else print "dequeue: empty" > ans_file
	}
	$1 == "flush" {
		printf "flush:" > ans_file
		while (front <= rear) printf " %d", queue[front++] > ans_file
		print "" > ans_file
		count = 0; sum = 0
	}
	END { if (!failed) finish() }
	' "$CASES"
}

# run_case 번호: 출력이 정답과 같고 프로그램이 오류 없이 끝나면 성공
run_case() {
	local code

	ASAN_OPTIONS=detect_leaks=1 timeout -k 1 "$TIME_LIMIT" "./$TARGET" \
		< "$tmp/$1.in" 2> /dev/null | head -c 1000000 | tr -d '\0' |
		sed 's/[[:space:]]*$//' > "$tmp/out"	# 줄 끝의 공백은 비교하지 않는다
	code=${PIPESTATUS[0]}
	((code == 0)) && cmp -s "$tmp/$1.ans" "$tmp/out"
}

# 빌드
if ! make > "$tmp/build" 2>&1; then
	echo "${RED}빌드에 실패했습니다.${RESET}"
	cat "$tmp/build"
	exit 1
fi
grep -A 3 'warning:' "$tmp/build"

split_cases > "$tmp/list"
if [[ -s $tmp/bad ]]; then
	cat "$tmp/bad"
	exit 1
fi

total=0 correct=0
while read -r number first last; do
	[[ -n $only ]] && ((10#$only != number)) && continue
	total=$((total + 1))
	if run_case "$number"; then
		correct=$((correct + 1))
		result="${GREEN}정답입니다${RESET}"
	else
		result="${RED}오답입니다${RESET}"
	fi
	echo "테스트 $number ($CASES $first~$last번째 줄): $result"
done < "$tmp/list"

if ((total == 0)); then
	echo "실행할 테스트케이스가 없습니다. $CASES에는 $(wc -l < "$tmp/list")개가 있습니다."
	exit 1
fi
echo "$total개 중 $correct개 정답"

# strip_comments < 파일: 주석을 공백으로 바꿔 출력한다. 문자열과 문자 상수 안은 그대로 둔다
strip_comments() {
	LC_ALL=C awk '
	{
		line = $0; out = ""; i = 1; n = length(line)
		while (i <= n) {
			c = substr(line, i, 1); two = substr(line, i, 2)
			if (in_comment) {
				if (two == "*/") { in_comment = 0; out = out " "; i += 2 } else i++
			} else if (two == "/*") {
				in_comment = 1; i += 2
			} else if (two == "//") {
				break
			} else if (c == "\"" || c == "\047") {
				j = i + 1
				while (j <= n && substr(line, j, 1) != c)
					j += substr(line, j, 1) == "\\" ? 2 : 1
				out = out substr(line, i, j - i + 1); i = j + 1
			} else {
				out = out c; i++
			}
		}
		print out
	}
	'
}

# 규칙: list_head의 next와 prev를 직접 쓰지 않는다 (주석은 검사하지 않음)
if strip_comments < "$SOURCE" |
	grep -qE '(->|\.)[[:space:]]*(next|prev)\b'; then
	echo "${RED}규칙 위반:${RESET} $SOURCE에서 next 또는 prev를 직접 사용했습니다."
	exit 1
fi
((correct == total)) || exit 1
if [[ -z $only ]]; then
	echo "${GREEN}모든 테스트를 통과했습니다!${RESET}"
fi
