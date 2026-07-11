/*          ПАРАЛЛЕЛЬНЫЙ АЛГОРИТМ РЕШЕНИЯ ЗАДАЧИ О ШИРИНЕ ГРАФА.
* 
Задача: дан граф с V вершинами. Дано K. Ответить на вопрос, существует ли такая перестановка номеров вершин,
чтобы между любыми двумя вершинами модуль "расстояния" был меньше либо равно K.

*/

#include <iostream>
#include <vector>
#include <cmath>
#include <clocale>
#include <ctime> 
#include <omp.h>
#include <algorithm>

using namespace std;

int V{}, K{};                           // V - вершины, K - задано
vector<vector<int>> graph{};           // Матрица смежности
vector<int> currentNumeration{};       // Текущая перестановка вершин, currentNumeration[i] — позиция вершины i в перестановке
vector<bool> usedVertexes{};           // Проверка, была ли вершина уже использована в перестановке
bool found{ 0 };                        // Флаг, указывающий, найдена ли подходящая перестановка

long long swapsCount{ 0 };          // Счетчики перестановок (для проверки)
long long paralleledSwapsCount{ 0 };

// Функция для генерации случайной симметричной матрицы смежности
void generateGraph()
{
    // Инициализируем матрицу нулями
    graph.resize(V, vector<int>(V, 0));

    int edge{};
    // Заполняем верхнюю часть матрицы случайными 0 или 1
    for (int i = 0; i < V; i++)
    {
        for (int j = i + 1; j < V; j++)
        {
            edge = rand() % 2;  // 0 или 1, 0 - между вершинами нет ребра, 1 - ребро есть.
            graph.at(i).at(j) = edge;
            graph.at(j).at(i) = edge;  // Зеркалим матрицу, т.е делаем граф неориентированным 
        }
    }

    cout << "Сгенерированная матрица смежности:" << endl;
    for (int i = 0; i < V; i++)
    {
        for (int j = 0; j < V; j++)
        {
            cout << graph.at(i).at(j) << " ";
        }
        cout << endl;
    }
}



// Проверка, подходит ли текущая перестановка
bool isGood()
{
    // Проходим по всем парам вершин
    for (int i = 0; i < V; i++)
    {
        for (int j = 0; j < V; j++)
        {
            if (graph.at(i).at(j)) // Если между двумя вершинами есть ребро
            {
                if (abs(currentNumeration.at(i) - currentNumeration.at(j)) > K) // Проверяем условие задачи
                {
                    return false;
                }
            }
        }
    }
    return true;
}

// Рекурсивная генерация всех перестановок вершин начиная с позиции pos
void generateSwaps(int pos, vector<int>& positionToVertex)
{
    int vertex{};
    if (found)
    {
        return;
    }


    if (pos == V)
    {
        for (int i = 0; i < V; ++i)
        {
            vertex = positionToVertex.at(i);
            currentNumeration.at(vertex) = i;
        }

        swapsCount++;

        if (isGood())
        {
            found = true;
        }
        return;
    }

    for (int i = 0; i < V; i++)
    {
        if (!usedVertexes.at(i)) // Если вершина i еще не использована в перестановке
        {
            usedVertexes.at(i) = true; // Помечаем вершину i как использованную
            positionToVertex.at(pos) = i; // Добавляем вершину i в текущую перестановку на позицию pos
            generateSwaps(pos + 1, positionToVertex); // Рекурсивно вызываем функцию для следующей позиции
            usedVertexes.at(i) = false; // Отменяем выбор вершины i (откат) для перебора других вариантов
        }
    }
}


// Распараллеленая рекурсивная генерация всех перестановок вершин начиная с позиции pos
void paralleledGenerateSwaps(int pos, vector<int>& positionToVertex, vector<bool>& usedVertexes)
{
    vector<int> localPositionToVertex{}; // Локальная копия positionToVertex для каждого потока
    vector<bool> localUsedVertexes{}; // Локальная копия usedVertexes для каждого потока


    if (found)
        return;

    if (pos == V)  // Если достигли конца перестановки (все вершины расставлены)
    {
        for (int i = 0; i < V; ++i)
        {
            int vertex = positionToVertex[i];
            currentNumeration[vertex] = i; // Заполняем currentNumeration на основе positionToVertex
        }

#pragma omp atomic
        paralleledSwapsCount++;

        if (isGood()) // Проверяем условие
        {
            found = true; 
        }
        return;
    }

    if (pos == 0)
    {
#pragma omp parallel for shared(found)
        for (int i = 0; i < V; i++)
        {
            if (found) continue;

            localPositionToVertex = positionToVertex; // Создаем локальную копию positionToVertex
            localUsedVertexes = usedVertexes; // Создаем локальную копию usedVertexes

            localUsedVertexes[i] = true; // Помечаем вершину i как использованную в локальной копии
            localPositionToVertex[pos] = i; // Добавляем вершину i в локальную перестановку на позицию pos

            paralleledGenerateSwaps(pos + 1, localPositionToVertex, localUsedVertexes); // Рекурсия
        }
    }
    else
    {
        for (int i = 0; i < V; i++)
        {
            if (!usedVertexes[i])
            {
                vector<int> localPositionToVertex = positionToVertex;
                vector<bool> localUsedVertexes = usedVertexes;

                localUsedVertexes[i] = true;
                localPositionToVertex[pos] = i;

                paralleledGenerateSwaps(pos + 1, localPositionToVertex, localUsedVertexes);
            }
        }
    }
}



int main()
{
    setlocale(LC_ALL, "Russian");
    srand(time(0));
    double start_time{}, end_time{};


    cout << "Введите количество вершин в графе: ";
    cin >> V;

    cout << "Введите требуемое K: ";
    cin >> K;

    vector<int> positionToVertex(V);

    // Генерируем случайную симметричную матрицу смежности
    generateGraph();

    currentNumeration.resize(V);
    usedVertexes.resize(V, false);

    start_time = omp_get_wtime();
    generateSwaps(0, positionToVertex);
    end_time = omp_get_wtime();

    if (found)
    {
        cout << "Найдена подходящая перестановка: " << endl;
        for (int i = 0; i < V; i++)
        {
            cout << "Вершина " << i << " стоит на позиции " << currentNumeration.at(i) << endl;
        }
    }
    else
    {
        cout << "Подходящей перестановки не существует" << endl;
    }

    cout << "Потраченное время с параллелизмом: " << end_time - start_time << endl;
    cout << "Колво проверенных перестановок: " << swapsCount << endl << endl;

    // Сбрасываем все переменные/вектора чтобы их снова использовать для параллельного алгоритма.
    found = false;
    fill(usedVertexes.begin(), usedVertexes.end(), false);
    fill(currentNumeration.begin(), currentNumeration.end(), 0);
    fill(positionToVertex.begin(), positionToVertex.end(), 0);

    start_time = omp_get_wtime();
    paralleledGenerateSwaps(0, positionToVertex, usedVertexes);
    end_time = omp_get_wtime();

    if (found)
    {
        cout << "Найдена подходящая перестановка: " << endl;
        for (int i = 0; i < V; i++)
        {
            cout << "Вершина " << i << " стоит на позиции " << currentNumeration.at(i) << endl;
        }
    }
    else
    {
        cout << "Подходящей перестановки не существует" << endl;
    }

    cout << "Потраченное время с параллелизмом: " << end_time - start_time << endl;
    cout << "Колво проверенных перестановок: " << paralleledSwapsCount << endl;

    return 0;
}
