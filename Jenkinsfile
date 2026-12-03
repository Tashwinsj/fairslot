pipeline {
  agent any
  stages {
    stage('Build and scheduler tests') {
      steps {
        sh 'cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure'
      }
    }
    stage('GPU leak check') {
      steps {
        sh 'python3 ci/gpu_leak_check.py --self-test'
        sh '''
          if ! python3 ci/gpu_leak_check.py; then
            sh ci/cupti_capture.sh leak_trace
            echo "Leak detected. Bisect with: git bisect start && git bisect bad && git bisect run ci/bisect_leak.sh"
            exit 1
          fi
        '''
      }
    }
  }
}
