# C/C++ Coding Rules

- 적용 대상: C/C++ 소스(`.c`, `.cpp`, `.h`, `.hpp`)에서 **새로 작성하거나
  수정하는 코드**.
- 수정 대상이 아닌 기존 줄을 이 규칙에 맞추려고 재포맷하지 않는다.
- 편집기의 탭 폭은 4칸으로 가정한다.
- 이 문서에 없는 사항은 같은 파일(없으면 같은 모듈)의 기존 코드를 따른다.

## 1. 들여쓰기와 공백

- 줄 앞 들여쓰기는 **탭(`\t`)만** 쓴다.
- 줄 중간·끝의 정렬용 공백(끝 주석 앞 등)은 **스페이스만** 쓴다.
- 제어문 키워드 뒤에 공백 1칸, 괄호 안쪽에는 공백을 넣지 않는다.
- 포인터/참조 기호는 타입 쪽에 붙인다.

```cpp
// ✅
if (a > b)
for (int i = 0; i < n; i++)
void Load(const std::string& path, Item* pItem);

// ❌
if( a > b )
if(a > b)
void Load(const std::string &path, Item *pItem);
```

## 2. 줄 길이

- 한 줄은 **최대 79열**. 탭 1개는 4열로 센다.
- 넘으면 `,` 또는 이항 연산자 뒤에서 개행하고, 이어지는 줄은 문장이
  시작된 줄보다 **탭 1개 더** 들여쓴다.

```cpp
	wxString msg = wxString::Format(wxT("Failed to save file: %s (%d)"),
		fileName, errorCode);
```

## 3. 주석

- 모든 주석은 **영어**로 쓴다.
- 함수 정의 앞에는 Doxygen 블록 **`/** */`** 를 둔다.
  - `@brief`는 필수. 매개변수가 있으면 `@param`, 반환형이 `void`가 아니면
    `@return`을 쓴다.
  - 새로 만드는 함수: 필수.
  - 기존 함수: 시그니처나 동작을 바꿀 때만 추가/갱신한다.
- C++에서 `//`는 다음 두 경우에만 쓴다.
  - 함수 본문 안에서 한 줄을 차지하는 독립 주석
  - 코드 줄 끝에 붙는 주석
- C 소스는 `/* */`를 쓴다. 단, 같은 파일(없으면 같은 모듈)의 기존 코드가
  이미 `//`를 쓰고 있으면 위 두 경우에 한해 `//`도 쓸 수 있다.
- 줄 끝 주석은 코드와 `//` 사이에 스페이스를 1칸 이상 둔다. 연속된
  여러 줄에 끝 주석이 있으면 `//` 시작 열을 스페이스로 맞춘다.

```cpp
/**
 * @brief Find the exchange rate of a currency.
 * @param code ISO 4217 currency code.
 * @return Exchange rate to KRW, or -1 if not found.
 */
double FindRate(const std::string& code)
{
	// Rates are stored with upper-case keys
	auto it = rateMap.find(ToUpper(code));
	if (it == rateMap.end())
		return -1;          // Not found
	return it->second;      // Rate to KRW
}
```

## 4. 중괄호 위치 (Allman)

- 함수, `class`/`struct`, `if`/`else`, `for`/`while`, `switch`,
  `try`/`catch`의 여는 `{`는 **개행 후 다음 줄**, 여는 문장과 같은
  들여쓰기에 둔다.
- `}`와 `else`는 서로 다른 줄에 둔다.

```cpp
// ✅
void Frame::OnRightClick(wxMouseEvent& event)
{
	if (a > b)
	{
		a = b;
	}
	else
	{
		b = a;
	}
}

// ❌
void Frame::OnRightClick(wxMouseEvent& event) {
	if (a > b) {
		a = b;
	} else {
		b = a;
	}
}
```

- **예외**: 함수 호출의 인자로 넘기는 람다는 `{`를 같은 줄에 둔다.
  본문은 호출문보다 탭 1개 더 들여쓰고, `});`는 호출문과 같은 열에 둔다.

```cpp
	CallAfter([this]() {
		Close(true);
	});
```

## 5. if/else 중괄호 생략

- 기본은 **항상 중괄호를 쓴다**.
- 다음을 **모두** 만족할 때만 생략할 수 있다.
  - 본문이 한 줄짜리 단일 문장이다.
  - 해당 `if`에 `else`/`else if`가 없다.
  - 본문이 또 다른 제어문(`if`, `for`, `while`, `switch`)이 아니다.
- 생략할 때 본문은 다음 줄에 탭 1개 더 들여쓴다. 조건과 같은 줄에
  쓰지 않는다.

```cpp
// ✅
if (a > b)
	a = 3;

// ❌ 같은 줄
if (a > b) a = 3;

// ❌ else가 있으면 중괄호 필수
if (a > b)
	a = 3;
else
	a = 0;
```

## 6. switch

- 모든 `switch`는 **`default:`를 포함**한다. 할 일이 없어도 `break;`만
  둔다.
- 모든 `case`와 `default`는 **`break;`로 끝낸다**.
- 의도적 fallthrough는 예외로, 이유를 주석으로 적는다(C++17 이상이면
  `[[fallthrough]];`도 함께 쓴다).
- 본문 없이 연달아 붙은 `case` 라벨은 fallthrough로 보지 않는다.
- `case` 라벨은 `switch`와 같은 열, 본문은 탭 1개 들여쓴다. `case`를
  들여쓰지 않고 `switch`와 같은 열에 두어 그만큼 줄 공간을 확보한다.

```cpp
	switch (type)
	{
	case TYPE_A:
	case TYPE_B:
		HandleAB();
		break;
	case TYPE_C:
		Prepare();
		// Type C shares the finishing step with type D
		[[fallthrough]];
	case TYPE_D:
		Finish();
		break;
	default:
		break;
	}
```

## 7. 헤더 파일

- include guard 형식은 `경로_파일명_H_`이다(Google 스타일).
  - 경로는 프로젝트 루트 기준이며, 루트에 있는 파일은 경로를 생략한다.
  - 전부 대문자로 쓰고 `/`, `.`, `-`는 `_`로 바꾼다.
  - 밑줄로 시작하지 않는다(`_X`, `__X`는 예약 식별자).
- `#endif` 뒤에 guard 이름을 주석으로 단다.

```cpp
// ledger_parser.h
#ifndef LEDGER_PARSER_H_
#define LEDGER_PARSER_H_

// ...

#endif // LEDGER_PARSER_H_

// src/ui/main-frame.h → SRC_UI_MAIN_FRAME_H_
```

## 출력 전 체크리스트

코드를 내놓기 전에 작성·수정한 줄을 대상으로 확인한다.

- [ ] 줄 앞 들여쓰기는 탭, 줄 중간·끝의 정렬은 스페이스
- [ ] 모든 줄이 79열 이내(탭=4열)
- [ ] `if (x)` 형태, `Type& x` / `Type* p` 형태
- [ ] 여는 `{`는 다음 줄(함수 인자 람다만 예외), `}`와 `else`는 다른 줄
- [ ] 중괄호 생략은 5절의 세 조건을 모두 만족할 때만
- [ ] 새 함수와 시그니처·동작을 바꾼 함수에 `/** */` 블록, 주석은 영어
- [ ] 모든 `switch`에 `default:`, 모든 `case`가 `break;`로 끝남
