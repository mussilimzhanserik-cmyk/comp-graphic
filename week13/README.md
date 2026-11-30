# 13-зертханалық жұмыс: нормальдар және жарық

Бұл жұмыста OpenGL 3.3 сахнасына төбе нормальдары қосылып, Lambert моделі
бойынша ambient және diffuse жарық есептелді. Жарық көзі кубтарды айналып,
жақтардың жарықтығы олардың бағытына сәйкес өзгереді.

## Негізгі формулалар

```glsl
vec3 N = normalize(worldNormal);
vec3 L = normalize(lightPos - worldPos);
float diffuse = max(dot(N, L), 0.0);
vec3 result = vec3(ambient) + diffuse * lightColor;
```

Біркелкі емес масштаб кезінде нормаль бағытын сақтау үшін:

```cpp
glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));
```

## Басқару

| Перне | Әрекет |
|---|---|
| `W A S D`, `Space`, `Shift` | Камераны жылжыту |
| Тінтуір / дөңгелек | Көзқарас / FOV |
| `1` | Жарық орбитасын қосу/тоқтату |
| `2` | Gouraud және Phong арасында ауысу |
| `3` | `max(dot, 0)` тәжірибесі |
| `4` | Қате/дұрыс normal matrix |
| `5` | Біркелкі емес масштаб |
| `O` / `L` | Ambient мәнін арттыру / азайту |
| `F12` | Скриншот сақтау |

## Жинау және іске қосу

Командаларды репозиторийдің түбірінен орындау керек. C++17 компиляторы мен CMake қажет;
GLFW және GLM алғашқы конфигурацияда автоматты жүктеледі.

```bash
cmake -S . -B build
cmake --build build --config Release
./build/bin/week13
```

Windows кезінде орындалатын файл `build/bin/Release/week13.exe` болуы мүмкін.

## Нәтижелер

Intel Iris Xe / OpenGL 3.3 ортасында жиналып, іске қосылды. Төмендегі 11 PNG
нақты framebuffer-ден сақталған; демо — 240 кадр, 30 FPS, 8 секунд.

Қайта шығару: `week13 --capture week13/screenshots` және
`week13 --video week13/demo/frames`.

### Негізгі Lambert жарығы

![Негізгі сахна](screenshots/01-lambert-basic.png)

### Ambient мәндері

| Ambient = 0 | Ambient = 0.42 |
|---|---|
| ![Ambient 0](screenshots/04-ambient-zero.png) | ![Ambient high](screenshots/05-ambient-high.png) |

### Normal matrix салыстыруы

| `mat3(model)` — қате | inverse-transpose — дұрыс |
|---|---|
| ![Қате normal](screenshots/06-wrong-normal.png) | ![Дұрыс normal](screenshots/07-correct-normal.png) |

### Gouraud және Phong

| Gouraud | Phong |
|---|---|
| ![Gouraud](screenshots/08-gouraud.png) | ![Phong](screenshots/09-phong.png) |

### Теріс diffuse әсері

| max жоқ | max бар |
|---|---|
| ![max жоқ](screenshots/10-without-max.png) | ![max бар](screenshots/11-with-max.png) |

Теріс dot ambient үлесін де азайтады. max қолданғанда жарыққа теріс қараған
бетте diffuse нөл болады, ал ambient сақталады.

## Қорғауға қысқаша жауаптар

- `max(dot(N,L),0)` жарыққа теріс қараған беттің diffuse үлесін нөлге теңестіреді.
- Ambient — сахнадағы жанама жарықтың қарапайым жуықтауы; тым жоғары мән көлеңке контрастын азайтады.
- Normal matrix бет нормалінің жанамаға перпендикуляр болып қалуын қамтамасыз етеді.
- Gouraud жарықты төбелерде есептейді, Phong оны әр фрагментте есептейді; Phong сапалырақ, бірақ қымбатырақ.

## Видео

![Жарық орбитасының қысқа демосы](demo/week13-lighting.gif)

[MP4 видеоны ашу](demo/week13-lighting.mp4)

## Пайдаланылған үлгі

[Апта 13 тапсырмаларының үлгісі](https://github.com/zangarpernebek06-web/computer-graphics-week13).
Тақырыптар мен тәжірибелер осы үлгіге сүйенеді. Іске асыру осы репозиторийдің
GLAD, камера және текстура құралдарын қолданады; сахна мен түсірілген материалдар бөлек жасалды.
