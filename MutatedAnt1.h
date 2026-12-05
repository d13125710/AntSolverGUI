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
#include "cantsystem.h"
#include <thread>
class CMutatedAnt :
	public CAntSystem
{
	double m_q0;
	double tau0;
	int m_noMut;
	int m_weight;

	int m_riterations;
	
	size_t m_noThreads;	// worker threads used to run the agents

	MatrixArrayTypeDouble m_eta;	// 1/d^beta, worked out once

	size_t decisionRule(size_t k, size_t step, std::mt19937 &rng, std::vector<double> &prob);
	size_t bestOfAll(size_t k, size_t c);
	void mutate(std::vector<size_t> &tour, std::mt19937 &rng);
	double heuristicValue(double tau, double eta) const
	{
		return (m_alpha == 1.0) ? fabs(tau) * eta : fabs(pow(tau, m_alpha)) * eta;
	}
	void runAgent(size_t k, unsigned int seed);
	virtual void evaporateAllPhero()
	{
		// m_noNodes/10 is 0 on problems under 10 cities, so never take the modulo of 0
		size_t period = (m_noNodes >= 10) ? (m_noNodes/10) : 1;
		if (m_iterations % period == 0)
		{
			
			for(size_t i =1;i<m_noNodes;i++)
			{
				size_t idx1=m_pWorstAntItt->getAntsCityTour()[i-1];
				size_t idx2=m_pWorstAntItt->getAntsCityTour()[i];
				m_newPheromoneMatrix->evaporate(idx1,idx2);
			}
		}
		else
			for(size_t i =1;i<m_noNodes;i++)
		{
			size_t idx1=m_WorstAntToDate.getAntsCityTour()[i-1];
			size_t idx2=m_WorstAntToDate.getAntsCityTour()[i];
			m_newPheromoneMatrix->evaporate(idx1,idx2);
		}
		//	CAntSystem::evaporateAllPhero();

	}

public:
	virtual void calculateHeuristicMatrix();

	// every agent's tour is already 3-opt'ed in runAgent, so a second 3-opt pass
	// ("greedy" local search) finds nothing and only costs time: skip it
	virtual void localSearch()
	{
		bool greed = m_LocalSearchGreed;
		m_LocalSearchGreed = false;
		CAntSystem::localSearch();
		m_LocalSearchGreed = greed;
	}

	virtual Tour getStats(){
		m_tourStats.bestTourToDate = m_BestAntToDate.getAntsCityTour();
		PopulateStats(m_Ants);
		return 	m_tourStats;
	}



	virtual void constructSolutions()
	{
		m_tourTime.startTimer();
		initAnts();
		// one seed per agent, drawn from the colony's generator, so a run gives the
		// same tours whatever the number of worker threads
		std::vector<unsigned int> seeds(m_Ants.size());
		for (size_t k = 0; k < m_Ants.size(); k++)
			seeds[k] = static_cast<unsigned int>(g_rndTravel());

		// the agents only read the shared heuristic matrix, distance matrix and
		// candidate lists, so each one builds, mutates and 3-opts its tour on its own thread
		size_t workers = (std::min)(m_noThreads, m_Ants.size());
		if (workers <= 1)
		{
			for (size_t k = 0; k < m_Ants.size(); k++)
				runAgent(k, seeds[k]);
		}
		else
		{
			std::vector<std::thread> pool;
			pool.reserve(workers);
			for (size_t t = 0; t < workers; t++)
			{
				pool.push_back(std::thread([this, t, workers, &seeds]()
				{
					for (size_t k = t; k < m_Ants.size(); k += workers)
						runAgent(k, seeds[k]);
				}));
			}
			for (size_t t = 0; t < pool.size(); t++)
				pool[t].join();
		}
		m_tourStats.tourAverageTime = (m_tourTime.getElapsedTime())/  m_Ants.size();
		m_tourTime.stopTimer();
		updateBestSoFarPath();
	}
	virtual void update()
	{

		if(this->distanceBetweenAnts(*m_pBestAntItt , m_BestAntToDate) <= 3)
		{
			for (size_t  i=0; i<m_noNodes; i++)	
			{
				for (size_t j=0; j< m_noNodes; j++)
				{
					//this->m_newPheromoneMatrix->set(i, j , tau0);
				}
			}
			m_noMut=1;
		}
		else if(this->m_newPheromoneMatrix->averageLambdaBranchingFactor(m_lambda) < 1.000001)
		{
			for (size_t  i=0; i<m_noNodes; i++)	
			{
				for (size_t j=0; j< m_noNodes; j++)
				{
					this->m_newPheromoneMatrix->set(i, j , tau0);
				}
			}
			m_riterations=0;
		}
		else
		{
			evaporateAllPhero();
				//	int weight =m_BestAntToDate.getNoNodes();
			double d_tau = m_weight/(double)m_BestAntToDate.getAntTourLength(); 
			for(size_t city = 1; city <m_BestAntToDate.getNoNodes(); city++)
			{
				size_t from = m_BestAntToDate.getCity(city-1);
				size_t to = m_BestAntToDate.getCity(city);
				this->m_newPheromoneMatrix->add(from , to , d_tau);	
			}
			if (m_riterations % 25 == 0)
		{
		//	CAntSystem::update();
			
		}


		}
		calculateHeuristicMatrix();
		//if(this->m_iterations % 5 == 0)
			m_riterations++;

	}
	virtual void initSystem()
	{
		double best_distance = (std::numeric_limits<double>::max)();
		std::vector<size_t> randomPath = m_pLocalSearch->greedyPath(static_cast<int>(m_noNodes));
		double dist=this->calculatePathLength(randomPath);
		m_BestAntToDate.setAntsTour(randomPath);
		
		m_pLocalSearch->three_opt_first(randomPath , m_nnList);
		m_BestAntToDate.setAntsTour(randomPath);
		m_BestAntToDate.setAntTourLength(static_cast<int>(this->calculateAntPathLength(m_BestAntToDate)));
		tau0 = 1.0/ ((double)m_noNodes * dist);
		for (size_t  i=0; i<m_noNodes; i++)	
		{
			for (size_t j=0; j< m_noNodes; j++)
				this->m_newPheromoneMatrix->set(i, j , tau0);
		}
		//added
		initAnts();
		calculateHeuristicMatrix();
		m_riterations=1;
	}
	


public:
	// number of agents (ants) the Mutated Ant runs each iteration
	static const size_t DEFAULT_AGENTS = 10;

	CMutatedAnt(Parameters &Par, std::vector<std::vector<int> > *matrix);
	void setThreadCount(size_t n) { m_noThreads = (n < 1) ? 1 : n; }
	virtual ~CMutatedAnt(void);


};

