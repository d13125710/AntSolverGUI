//************************************
// written by Gareth Hunter DIT Kevin Street artefact's for dissertation 
// MSc advanced software engineering Aug 2014
// The artefacts are available under the GNU license for download and modification
// any questions please email me at gar_hunter@yahoo.com
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
// ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
// WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
// DISCLAIMED. IN NO EVENT SHALL <COPYRIGHT HOLDER> BE LIABLE FOR ANY
// DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
// (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
// LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
// ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
// SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
//************************************
#include "StdAfx.h"
#pragma once

#include <vector>
#include <random>
#include <time.h>
#include <math.h>

#include <algorithm>    // std::random_shuffle


#include "CAnt.h"
#include "CLocalSearch.h"
#include "PheroMatrix.h"
#include "Utils.h"

#include "Log.h"
#include "ProblemSolver.h"

#include "StopWatch.h"

typedef std::vector<std::vector<double> > MatrixArrayTypeDouble;
typedef std::vector<std::vector<int> > MatrixArrayTypeInt;

using namespace std;


class CAntSystem : public iProblemSolver
{

	
	void calculateNearestNeigbhor(size_t NUMOFANTS=20);

protected:



	//antlogger::CLog clog;

	//newTour m_tourStats;
	bool m_bLocalSearch , m_LocalSearchOpt2 , m_LocalSearchOpt3 , m_LocalSearchGreed;
	std::mt19937 g_rndTravel;
	CAnt m_RestartBestAnt;
	PheroMatrix *m_newPheromoneMatrix;
	CLocalSearch *m_pLocalSearch;

	CAnt m_WorstAntToDate;
	CAnt m_BestAntToDate;
	CAnt *m_pWorstAntItt, *m_pBestAntItt;

	MatrixArrayTypeDouble *m_heuristicMatrix;

	MatrixArrayTypeDouble * HeuristicMatrix() const {
		return m_heuristicMatrix; 
	}
	void HeuristicMatrix(MatrixArrayTypeDouble * val) 
	{ 
		m_heuristicMatrix = val; 
	}

	MatrixArrayTypeInt  *m_distanceMatrix;
	long irreationSinceLastBest;
	

	std::vector<CAnt> m_Ants;
	std::vector<size_t> m_randomPath;
	std::vector<double> t_prob;
	std::vector<double> m_strength;


	std::vector<std::vector<size_t> > m_nnList;

    size_t m_noNodes;
    double m_alpha;
    double m_beta;
    double m_rho;

	double m_lambda;




protected:


	void initMatrix(MatrixArrayTypeInt &distanceMatrix);
	void Create(Parameters& Par);
	double calculatePathLength(const std::vector<size_t> &currentPath) const;
	double calculatePathLength2(const std::vector<size_t> &currentPath) const;
	double calculateAntPathLength(CAnt &ant) const {
		size_t  start, end;
		double d = 0;
		for ( size_t i=1; i<ant.getNoNodes(); i++)
		{
			start = ant.getCity(i-1);//[i-1];
			end = ant.getCity(i);
			d += (*m_distanceMatrix)[start][end];	
		}
		return d;
	}
	
	
	
	virtual void evaporateAllPhero();
	void adjustPheremone(size_t antPos);
	void decisionRule(size_t k, size_t step, normal_distribution<double> &rndSelTrsh);
	size_t rouletteSelect(size_t k, size_t c, double x);

	void PopulateStats(std::vector<CAnt> &AntPaths);

	long distanceBetweenAnts( const CAnt &worseA, const CAnt &best);

	//virtual
public:
	virtual Tour getStats(){
		PopulateStats(m_Ants);
		return 	m_tourStats;
	}



	CAntSystem(Parameters& Par, MatrixArrayTypeInt *distanceMatrix);
	void initAnts();
	virtual void constructSolutions();
	virtual bool updateBestSoFarPath();
	virtual void update();
	virtual void calculateHeuristicMatrix();	
	virtual ~CAntSystem(void);
	virtual void initPheromones();
	
	virtual void initSystem()
	{
		initPheromones();
		initAnts();
		calculateHeuristicMatrix();
	}
/*
	void incrementItteration() {
		m_iterations++;
	}

	int getItteration() const{
		return m_iterations;
	}
*/
	const std::vector<size_t> &getBestSoFarPath(){
		return m_BestAntToDate.getAntsCityTour();
	}
	double getBestPathLengthSofar()	{
		return m_BestAntToDate.getAntTourLength();
	}
protected:
	CAnt & getBestAntToDate(){
		return this->m_BestAntToDate;
	}
	const CAnt& getWorstAntTodate() const {
		return m_WorstAntToDate;
	}



	const CAnt& getAnt(size_t pos) const{
      return m_Ants[pos];
    }
	//************************************
	// Method:    localSearch
	// FullName:  CAntSystem::localSearch
	// Access:    public 
	// Returns:   void
	// Qualifier:
	//************************************
public:

	void localSearch()
	{

		if(m_LocalSearchOpt2)
			for(int i = 0; i < m_Ants.size(); i++)
			{
				m_pLocalSearch->opt2(m_Ants[i].getAntsCityTour());
				m_Ants[i].setAntTourLength((int)this->calculateAntPathLength(m_Ants[i]));
			}
		if(m_LocalSearchOpt3)
			for(int i = 0; i < m_Ants.size(); i++)
			{
				m_pLocalSearch->opt3(m_Ants[i].getAntsCityTour());
				m_Ants[i].setAntTourLength((int)this->calculateAntPathLength(m_Ants[i]));
			}
		if(m_LocalSearchGreed)
			for(int i = 0; i < m_Ants.size(); i++)
			{
				m_pLocalSearch->three_opt_first(m_Ants[i].getAntsCityTour() , m_nnList);
				m_Ants[i].setAntTourLength((int)this->calculateAntPathLength(m_Ants[i]));
			}

		updateBestSoFarPath();
	}


	
};

