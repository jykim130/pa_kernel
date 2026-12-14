#!/usr/bin/env bash
#
# test.sh: pa2.c를 빌드하고 testcases.txt의 테스트케이스를 채점한다.
#
#   bash test.sh          전체 테스트
#   bash test.sh 3        3번만
#
# 테스트케이스는 testcases.txt에 추가한다. 빈 줄로 테스트케이스를 구분한다.
# 정답은 이 스크립트가 명령을 보고 계산하므로 따로 적지 않는다.

TARGET=pa2
CASES=testcases.txt
TIME_LIMIT=3	# 초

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
	LC_ALL=C awk -v dir="$tmp" -v file="$CASES" -v MEM_SIZE=32 -v MAX_FILES=8 '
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
	function number(s) { return s ~ /^-?[0-9]+$/ }
	function answer(result) { print $1 ": " result > ans_file }

	NR == 1 { sub(/^\357\273\277/, "") }
	{ gsub(/\r/, ""); gsub(/^[ \t]+|[ \t]+$/, "") }
	$0 == "" { finish(); next }

	!open {
		open = 1; n++; first = NR
		in_file = dir "/" n ".in"; ans_file = dir "/" n ".ans"
		printf "" > ans_file
		size = 0
		for (i = 0; i < MEM_SIZE; i++) data[i] = "\\0"
		for (i = 3; i < 3 + MAX_FILES; i++) used[i] = 0
	}
	{ last = NR; print > in_file }

	$1 == "open" {
		if (NF != 1) bad("잘못된 명령입니다")
		for (fd = 3; fd < 3 + MAX_FILES; fd++) if (!used[fd]) break
		if (fd == 3 + MAX_FILES) { answer("-24 EMFILE"); next }
		used[fd] = 1; pos[fd] = 0
		answer(fd)
		next
	}

	$1 !~ /^(close|read|write|lseek|ioctl|badread|badwrite)$/ { bad("잘못된 명령입니다") }
	NF != ($1 == "close" ? 2 : 3) { bad("인자의 개수가 맞지 않습니다") }
	!number($2) { bad("fd는 숫자여야 합니다") }
	$1 ~ /read$|^badwrite$/ && (!number($3) || $3 < 1 || $3 > 100) { bad("크기는 1부터 100까지입니다") }
	$1 == "lseek" && !number($3) { bad("위치는 숫자여야 합니다") }
	$1 == "write" && length($3) > 79 { bad("문자열은 79자까지입니다") }
	$1 == "ioctl" && $3 !~ /^(size|clear|unknown)$/ { bad("ioctl에는 size, clear, unknown만 쓸 수 있습니다") }

	{ fd = $2 + 0 }
	!((fd in used) && used[fd]) { answer("-9 EBADF"); next }

	$1 == "close" { used[fd] = 0; answer(0) }
	$1 == "lseek" {
		if ($3 < 0 || $3 > MEM_SIZE) answer("-22 EINVAL")
		else { pos[fd] = $3 + 0; answer(pos[fd]) }
	}
	$1 == "ioctl" {
		if ($3 == "size") answer("0 " size)
		else if ($3 == "unknown") answer("-25 ENOTTY")
		else {
			size = 0
			for (i = 0; i < MEM_SIZE; i++) data[i] = "\\0"
			answer(0)
		}
	}
	$1 == "read" {
		text = ""
		for (count = 0; count < $3 && pos[fd] < size; count++) text = text data[pos[fd]++]
		answer(count (count ? " " text : ""))
	}
	$1 == "write" {
		if (pos[fd] >= MEM_SIZE) { answer("-28 ENOSPC"); next }
		for (count = 0; count < length($3) && pos[fd] < MEM_SIZE; count++)
			data[pos[fd]++] = substr($3, count + 1, 1)
		if (pos[fd] > size) size = pos[fd]
		answer(count)
	}
	$1 == "badread" { answer(pos[fd] < size ? "-14 EFAULT" : 0) }
	$1 == "badwrite" { answer(pos[fd] < MEM_SIZE ? "-14 EFAULT" : "-28 ENOSPC") }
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

((correct == total)) || exit 1
if [[ -z $only ]]; then
	echo "${GREEN}모든 테스트를 통과했습니다!${RESET}"
fi
