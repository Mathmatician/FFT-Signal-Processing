#include <iostream>
#include <vector>
#include <thread>

template<typename T>
using VECTOR = std::vector<T>;

template<typename T>
using MATRIX = std::vector<std::vector<T>>;


template<typename T>
const int RowSize(const MATRIX<T>& mtx)
{
	return mtx.size();
}

template<typename T>
const int ColumnSize(const MATRIX<T>& mtx)
{
	if (mtx.size() > 0)
		return mtx[0].size();

	return 0;
}

template<typename T>
MATRIX<T> CreateMatrix(int rowSize, int colSize)
{
	T initVal;
	return MATRIX<T>(rowSize, VECTOR<T>(colSize, initVal));
}
	
template<typename T>
MATRIX<T> CreateMatrix(int rowSize, int colSize, T initVal)
{
	return MATRIX<T>(rowSize, VECTOR<T>(colSize, initVal));
}

template<typename T>
void ClearMatrix(MATRIX<T>& A)
{
	const unsigned int num_of_threads = std::thread::hardware_concurrency();
	std::vector<std::thread> thrds;
	const int rowSize = RowSize(A);

	for (unsigned int r = 0; r < num_of_threads; r++)
	{
		thrds.emplace_back([&A, rowSize, num_of_threads, r](){
			int row = r;

			while (row < rowSize)
			{
				A[row].clear();
				row += num_of_threads;
			}
		});
	}

	for (auto& th : thrds)
		th.join();

	A.clear();
}

template<typename T>
MATRIX<T> Transpose(const MATRIX<T>& A)
{
	MATRIX<T> res;
	VECTOR<T> tempVec;
	const int rowSize = RowSize(A);
	const int colSize = ColumnSize(A);

	for (int c = 0; c < colSize; c++)
	{
		for (int r = 0; r < rowSize; r++)
		{
			tempVec.push_back(A[r][c]);
		}
		res.push_back(tempVec);
		tempVec.clear();
	}
	return res;
}

template<typename T>
MATRIX<T> Multiply(const MATRIX<T>& A, const MATRIX<T>& B)
{
	const int a_rowSize = RowSize(A);
	const int a_colSize = ColumnSize(A);
	const int b_rowSize = RowSize(B);
	const int b_colSize = ColumnSize(B);
	std::vector<std::thread> thrds;
	const int num_of_threads = 1; //std::thread::hardware_concurrency();

	if (a_colSize == b_rowSize && b_rowSize != 0)
	{
		MATRIX<T> result = CreateMatrix<T>(a_rowSize, b_colSize);
		
		for (int i = 0; i < num_of_threads; i++)
		{
			thrds.emplace_back([i, A, B, a_rowSize, a_colSize, b_colSize, num_of_threads, &result] () {
				int a_row = 0;
				int b_col = i;
				T val;
				
				while (a_row < a_rowSize)
				{
					val = 0;
					if (b_col >= b_colSize)
					{
						int a_incrementor = b_col / b_colSize;
						b_col = b_col % b_colSize;
						a_row += a_incrementor;
					}

					if (a_row < a_rowSize && b_col < b_colSize)
					{
						for (int k = 0; k < a_colSize; k++)
						{
							T A_elm = A[a_row][k];
							T B_elm = B[k][b_col];
							val += A_elm * B_elm;
						}
						result[a_row][b_col] = val;
					}
					b_col += num_of_threads;
				}
			});
		}

		for (auto& th : thrds)
			th.join();

		return result;
	}

	return {};
}

template<typename T>
void MultiplyScalar(MATRIX<T>& A, const T scalar)
{
	std::vector<std::thread> thrds;
	const int num_of_threads = std::thread::hardware_concurrency();
	const int rowSize = RowSize(A);
	const int colSize = ColumnSize(A);

	for (int i = 0; i < num_of_threads; i++)
	{
		thrds.emplace_back([i, rowSize, colSize, num_of_threads, scalar, &A](){
			int r = 0;
			int c = i;

			while (r < rowSize)
			{
				if (c >= colSize)
				{
					int r_incrementor = c / colSize;
					r += r_incrementor;
					c = c % colSize;
				}
				
				if (r < rowSize && c < colSize)
					A[r][c] *= scalar;

				c += num_of_threads;
			}
		});
	}

	for (auto& th : thrds)
		th.join();
}

template<typename T>
MATRIX<T> Add(const MATRIX<T>& A, const MATRIX<T>& B)
{
	std::vector<std::thread> thrds;
	const int num_of_threads = std::thread::hardware_concurrency();
	const int a_rowSize = RowSize(A);
	const int a_colSize = ColumnSize(A);
	const int b_rowSize = RowSize(B);
	const int b_colSize = ColumnSize(B);

	if (a_rowSize > 0 && a_rowSize == b_rowSize && a_colSize == b_colSize)
	{
		MATRIX<T> result = CreateMatrix<T>(a_rowSize, b_colSize);

		for (int i = 0; i < num_of_threads; i++)
		{
			thrds.emplace_back([i, A, B, a_rowSize, a_colSize, num_of_threads, &result](){
				int r = 0;
				int c = i;
				

				while (r < a_rowSize)
				{
					if (c >= a_colSize)
					{
						int r_incrementor = c / a_colSize;
						r += r_incrementor;
						c = c % a_colSize;
					}
					
					if (r < a_rowSize && c < a_colSize)
					{
						T A_elm = A[r][c];
						T B_elm = B[r][c];
						result[r][c] = A_elm + B_elm;
					}

					c += num_of_threads;
				}
			});
		}

		for (auto& th : thrds)
			th.join();

		return result;
	}

	return {};
}

template<typename T>
MATRIX<T> Subtract(const MATRIX<T>& A, const MATRIX<T>& B)
{
	MATRIX<T> nB = B;
	T n_1 = T(-1.0);
	MultiplyScalar(nB, n_1);
	return Add(A, nB);
}

template<typename T>
MATRIX<T> Invert(const MATRIX<T>& A)
{
	int rowSize = RowSize(A);
	int colSize = ColumnSize(A);
	T initValue = 0.5;

	if (rowSize != colSize && rowSize == 0)
		return {};

	MATRIX<T> weights = CreateMatrix(colSize, rowSize, initValue);
	MATRIX<T> Id_mtx = Multiply(A, weights);

	int rowSize_Id = RowSize(Id_mtx);
	int colSize_Id = ColumnSize(Id_mtx);

	for (int r = 0; r < rowSize_Id; r++)
	{
		for (int c = 0; c < colSize_Id; c++)
		{
			if (r == c)
				Id_mtx[r][c] = 1;
			else
				Id_mtx[r][c] = 0;
		}
	}

	MATRIX<T> res;
	MATRIX<T> gradient = weights;
	MATRIX<T> firstTerm;
	MATRIX<T> secondTerm = Multiply(A, weights);
	T prev_w;
	const T h = 0.00001;
	const T learnRate = 0.01;

	for (int i = 0; i < 100; i++)
	{
		for (int r = 0; r < rowSize_Id; r++)
		{
			for (int c = 0; c < colSize_Id; c++)
			{
				ClearMatrix(res);
				ClearMatrix(firstTerm);
				ClearMatrix(secondTerm);

				secondTerm = Multiply(A, weights);
				prev_w = weights[r][c];
				weights[r][c] += h;
				firstTerm = Multiply(A, weights);
				weights[r][c] = prev_w;
				res = Subtract(firstTerm, secondTerm);
				MultiplyScalar(res, 1.0/h);

				for (auto& rw : res)
				{
					for (auto& cl : rw)
					{
						weights[r][c] -= cl * learnRate;
					}
				}
			}
		}
	}

	res = Multiply(A, weights);

	return res;
}

template<typename T>
void RemoveRow(MATRIX<T>& mtx, int rowIndex)
{
	if (rowIndex >= 0 && rowIndex < RowSize(mtx))
	{
		mtx[rowIndex].clear();
		mtx.erase(mtx.begin() + rowIndex);
	}
}

template<typename T>
void RemoveColumn(MATRIX<T>& mtx, int colIndex)
{
	if (colIndex >= 0 && colIndex < ColumnSize(mtx))
	{
		int const rowSize = RowSize(mtx);
		for (int r = 0; r < rowSize; r++)
		{
			mtx[r].erase(mtx[r].begin() + colIndex);
		}
	}
}

template<typename T>
void AppendMatrix(MATRIX<T>& mtx1, MATRIX<T>& mtx2)
{
	const int rowSize_mtx1 = RowSize(mtx1);
	const int rowSize_mtx2 = RowSize(mtx2);
	const int colSize_mtx2 = ColumnSize(mtx2);

	if (rowSize_mtx1 == 0)
	{
		mtx1 = mtx2;
	}
	else if (rowSize_mtx1 == rowSize_mtx2 && rowSize_mtx1 != 0)
	{
		for (int r = 0; r < rowSize_mtx2; r++)
		{
			for (int c = 0; c < colSize_mtx2; c++)
			{
				mtx1[r].push_back(mtx2[r][c]);
			}
		}
	}
}

template<typename T>
void AppendMatrixToColumn(MATRIX<T>& a, MATRIX<T>& b)
{
	const int colSize_a = ColumnSize(a);
	const int rowSize_b = RowSize(b);
	const int colSize_b = ColumnSize(b);

	if (colSize_a == colSize_b)
	{
		for (int r = 0; r < rowSize_b; r++)
		{
			a.push_back(b[r]);
		}
	}
}

template<typename T>
MATRIX<T> CopyColumn(MATRIX<T>& mtx, int col)
{
	const int rowSize = RowSize(mtx);
	const int colSize = ColumnSize(mtx);
	MATRIX<T> result;

	if (rowSize > 0 && col < colSize)
	{
		result = CreateMatrix<T>(rowSize, 1);

		for (int r = 0; r < rowSize; r++)
		{
			result[r][0] = mtx[r][col];
		}
	}
	else
	{
		std::cout << "ERROR: Can't copy matrix column at index " << col << "." << std::endl;
	}
	return result;
}

template<typename T>
bool isMtx2x2(MATRIX<T>& mtx)
{
    return (RowSize(mtx) == 2 && ColumnSize(mtx) == 2);
}

template<typename T>
T Determinate_2x2(MATRIX<T>& mtx)
{
	T res;
    if (!isMtx2x2(mtx))
    {
        std::cout << "ERROR: Matrix must be 4x4" << std::endl;
        return res;
    }
    return (mtx[0][0] * mtx[1][1]) - (mtx[0][1] * mtx[1][0]);
}

template<typename T>
T Determinate(MATRIX<T>& mtx)
{
    if (isMtx2x2(mtx))
        return Determinate_2x2(mtx);

    const int colSize = ColumnSize(mtx);
    T sum = T();
    MATRIX<T> n_mtx;
    int sign_val = 1;

    for (int c = 0; c < colSize; c++)
    {
        n_mtx = mtx;
        RemoveRow(n_mtx, 0);
        RemoveColumn(n_mtx, c);
        if (c % 2 != 0)
            sign_val = -1;
        else
            sign_val = 1;

        sum += sign_val * (mtx[0][c]) * Determinate(n_mtx);
    }
    return sum;
}

template<typename T>
void Display(VECTOR<T>& vec)
{
	for (auto& elm : vec)
		std::cout << elm << " ";

	std::cout << std::endl;
}

template<typename T>
void Display(MATRIX<T>& mtx)
{
	for (auto& row : mtx)
		Display(row);

	std::cout << std::endl;
}
